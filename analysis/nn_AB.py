#!/usr/bin/env python3
"""
nn_AB.py — Two-version honest reconstruction (auto-detects detector config).

Works on ALL THREE configurations with no edits:
  - Dual emulsion   (NIT + OPERA present)      -> outputs EMULSION_nn_*
  - NIT-only        (only NIT layers populated) -> outputs NIT_nn_*
  - OPERA-only      (only OPERA layers)          -> outputs OPERA_nn_*

The configuration is detected from the InNIT / InOPERA flags in the ntuple.

  OPTION A — IDEALISED dE/dx proxy
      GrainDensity = Edep / TrackLength  (continuous, no noise)

  OPTION B — REALISTIC discretised grain counting with Poisson noise
      GrainCount  = Poisson( k * Edep )      [integer]
      k = grains per MeV deposited, calibrated per emulsion type.

Usage: python nn_AB.py EMULSION_output.root
"""

import sys, os
import numpy as np
import uproot
import pandas as pd
import matplotlib.pyplot as plt
from sklearn.model_selection import train_test_split
from sklearn.preprocessing import StandardScaler
import torch
import torch.nn as nn
import torch.optim as optim
from torch.utils.data import DataLoader, TensorDataset
from scipy.optimize import curve_fit
from scipy.stats import norm

torch.manual_seed(42)
np.random.seed(42)

K_GRAINS_PER_MEV = {
    "NIT":   2600.0,   # ultra-fine grain emulsion
    "OPERA":   70.0,   # standard nuclear emulsion
}

# ================================================================
# 0. DETECT DETECTOR CONFIGURATION
# ================================================================
def detect_config(df):
    n_nit   = int((df["InNIT"]   == 1).sum()) if "InNIT"   in df.columns else 0
    n_opera = int((df["InOPERA"] == 1).sum()) if "InOPERA" in df.columns else 0

    if n_nit > 0 and n_opera > 0:
        mode, prefix, emulsion = "dual", "EMULSION", None
    elif n_nit > 0:
        mode, prefix, emulsion = "nit", "NIT", "NIT"
    elif n_opera > 0:
        mode, prefix, emulsion = "opera", "OPERA", "OPERA"
    else:
        mode, prefix, emulsion = "dual", "EMULSION", None

    if mode == "nit":
        layer_cols = ["L_NIT1", "L_NIT2"]
    elif mode == "opera":
        layer_cols = ["L_OPERA1", "L_OPERA2"]
    else:
        layer_cols = ["L_NIT1", "L_OPERA1", "L_OPERA2", "L_NIT2"]

    return dict(mode=mode, prefix=prefix, emulsion=emulsion,
                layer_cols=layer_cols, n_nit=n_nit, n_opera=n_opera)

# ================================================================
# 1. LOAD & ENGINEER
# ================================================================
def load_and_engineer(root_file, cfg):
    f = uproot.open(root_file)
    df = f["EMULSION"].arrays(library="pd")
    n_raw = len(df)

    TL_MIN_UM = 15.0
    mask = (df["Ep"] > 0.1) & (df["TrackLength"] * 1000.0 >= TL_MIN_UM)
    n_ep   = int((df["Ep"] > 0.1).sum())
    df = df[mask].reset_index(drop=True)

    print(f"\n  Loaded {n_raw} raw events from {root_file}")
    print(f"  After Ep>0.1 MeV            : {n_ep}")
    print(f"  After +TrackLength>={TL_MIN_UM:.0f}um : {len(df)}"
          f"  ({100.*len(df)/max(n_ep,1):.1f}% of Ep-cut events kept)")
    print(f"  Detected configuration: {cfg['mode'].upper()} "
          f"(NIT={cfg['n_nit']}, OPERA={cfg['n_opera']})")

    TL_um   = np.maximum(df["TrackLength"].values * 1000., 1e-3)
    TL_safe = TL_um / 1000.

    if cfg["mode"] == "dual":
        L_NIT   = df["L_NIT1"].values + df["L_NIT2"].values
        L_OPERA = df["L_OPERA1"].values + df["L_OPERA2"].values
        is_NIT_dominant = (L_NIT > L_OPERA).astype(float)
        k_per_event = is_NIT_dominant * K_GRAINS_PER_MEV["NIT"] + \
                      (1.0 - is_NIT_dominant) * K_GRAINS_PER_MEV["OPERA"]
    else:
        k_per_event = np.full(len(df), K_GRAINS_PER_MEV[cfg["emulsion"]])
    df["k_grains_per_MeV"] = k_per_event

    df["GrainDensity_A"] = df["Edep"].values / TL_safe

    expected_grains = k_per_event * df["Edep"].values
    expected_grains = np.clip(expected_grains, 0.01, None)
    grain_count = np.random.poisson(expected_grains).astype(float)
    df["GrainCount_B"]  = grain_count
    df["GrainsPerUm_B"] = grain_count / TL_um

    dx = df["EndX"] - df["StartX"]
    dy = df["EndY"] - df["StartY"]
    dz = df["EndZ"] - df["StartZ"]
    df["Displacement"]  = np.sqrt(dx**2 + dy**2 + dz**2)
    df["Straightness"]  = (df["Displacement"].values / TL_safe).clip(0, 1)

    th = df["theta_p"].values * np.pi / 180.0
    df["cos2theta"]     = np.cos(th)**2
    df["sin2theta"]     = np.sin(2*th)
    df["TrackLength2"]  = df["TrackLength"]**2
    df["LogTrackLength"]= np.log(TL_um + 1.0)

    n_hit = ((df["L_NIT1"]>0).astype(int) + (df["L_OPERA1"]>0).astype(int) +
             (df["L_OPERA2"]>0).astype(int) + (df["L_NIT2"]>0).astype(int))
    df["NLayersHit"]    = n_hit
    df["Contained"]     = (n_hit == 1).astype(float)
    df["RelZ"]          = df["StartZ"]

    return df


def get_feature_sets(df, cfg):
    common = [
        "TrackLength", "theta_p", "Layer",
        *cfg["layer_cols"],
        "StartZ",
        "Displacement", "Straightness",
        "cos2theta", "sin2theta",
        "TrackLength2", "LogTrackLength",
        "RelZ", "NLayersHit", "Contained",
    ]
    feat_A = common + ["GrainDensity_A"]
    feat_B = common + ["GrainCount_B", "GrainsPerUm_B"]
    feat_A = [f for f in feat_A if f in df.columns]
    feat_B = [f for f in feat_B if f in df.columns]
    return {
        "Option A (idealised)":    feat_A,
        "Option B (realistic)":    feat_B,
    }

# ================================================================
# 2. NETWORK
# ================================================================
class ResBlock(nn.Module):
    def __init__(self, dim):
        super().__init__()
        self.net = nn.Sequential(
            nn.Linear(dim, dim), nn.ReLU(), nn.Linear(dim, dim),
        )
        self.act = nn.ReLU()
    def forward(self, x):
        return self.act(x + self.net(x))

class Net(nn.Module):
    def __init__(self, in_dim):
        super().__init__()
        self.net = nn.Sequential(
            nn.Linear(in_dim, 128), nn.ReLU(), nn.Dropout(0.05),
            ResBlock(128), ResBlock(128),
            nn.Linear(128, 64), nn.ReLU(), ResBlock(64),
            nn.Linear(64, 32), nn.ReLU(),
            nn.Linear(32, 1),
        )
    def forward(self, x):
        return self.net(x)

# ================================================================
# 3. TRAIN
# ================================================================
def train_model(X_tr, y_tr, X_vl, y_vl, in_dim, name,
                epochs=500, lr=1e-3, batch=256):
    Xt = torch.FloatTensor(X_tr); yt = torch.FloatTensor(y_tr).unsqueeze(1)
    Xv = torch.FloatTensor(X_vl); yv = torch.FloatTensor(y_vl).unsqueeze(1)
    dl = DataLoader(TensorDataset(Xt, yt), batch_size=batch,
                    shuffle=True, drop_last=True)

    model = Net(in_dim)
    opt   = optim.Adam(model.parameters(), lr=lr, weight_decay=1e-5)
    sch   = optim.lr_scheduler.CosineAnnealingLR(opt, T_max=epochs)
    crit  = nn.MSELoss()

    tl, vl = [], []
    best_v, best_state = float("inf"), None

    for ep in range(epochs):
        model.train(); s = 0.
        for xb, yb in dl:
            p = model(xb); loss = crit(p, yb)
            opt.zero_grad(); loss.backward(); opt.step()
            s += loss.item()*len(xb)
        tr = s / len(X_tr)
        model.eval()
        with torch.no_grad():
            v = crit(model(Xv), yv).item()
        tl.append(tr); vl.append(v); sch.step()
        if v < best_v:
            best_v, best_state = v, model.state_dict().copy()
        if (ep+1) % 100 == 0:
            print(f"    [{name}] ep {ep+1:3d}/{epochs}  train={tr:.4f}  val={v:.4f}")

    model.load_state_dict(best_state)
    return model, tl, vl

# ================================================================
# 4. MAIN
# ================================================================
def main():
    rf = sys.argv[1] if len(sys.argv) > 1 else "EMULSION_output.root"

    df0 = uproot.open(rf)["EMULSION"].arrays(library="pd")
    cfg = detect_config(df0)
    del df0

    df = load_and_engineer(rf, cfg)
    sets = get_feature_sets(df, cfg)
    y = df["En_true"].values
    PFX = cfg["prefix"]

    En_angle = df["En_reco"].values
    Rum = df["TrackLength"].values * 1000.
    Ep  = df["Ep"].values
    m   = Rum > 1
    (a_fit, b_fit), _ = curve_fit(lambda R,a,b: a*np.power(R,b),
                                  Rum[m], Ep[m], p0=[0.1, 0.6])
    En_track_anal = 2.0 * a_fit * np.power(Rum, b_fit)

    idx = np.arange(len(y))
    _, idx_test = train_test_split(idx, test_size=0.15, random_state=42)
    y_te = y[idx_test]
    Ea_te = En_angle[idx_test]
    Et_te = En_track_anal[idx_test]

    results = {}
    for name, feats in sets.items():
        print(f"\n{'='*65}")
        print(f"  {name}: {len(feats)} features")
        print(f"  {feats}")
        print(f"{'='*65}")

        X = df[feats].values
        Xtmp, Xte, ytmp, yte = train_test_split(X, y, test_size=0.15, random_state=42)
        Xtr, Xvl, ytr, yvl = train_test_split(Xtmp, ytmp, test_size=0.176, random_state=42)

        sc = StandardScaler()
        Xtr_s = sc.fit_transform(Xtr)
        Xvl_s = sc.transform(Xvl)
        Xte_s = sc.transform(Xte)

        model, tl, vl = train_model(Xtr_s, ytr, Xvl_s, yvl,
                                    in_dim=len(feats), name=name)
        model.eval()
        with torch.no_grad():
            pred = model(torch.FloatTensor(Xte_s)).numpy().flatten()

        res  = pred - yte
        rmse = np.sqrt(np.mean(res**2))
        bias = np.mean(pred) - np.mean(yte)
        corr = np.corrcoef(yte, pred)[0,1]

        print(f"\n    RMSE = {rmse:.3f} MeV")
        print(f"    Bias = {bias:+.3f} MeV ({bias/np.mean(yte)*100:+.1f} %)")
        print(f"    Corr = {corr:.4f}")

        results[name] = dict(pred=pred, y_test=yte, residual=res,
                             rmse=rmse, bias=bias, corr=corr,
                             train_loss=tl, val_loss=vl, features=feats)

    # ============================================================
    # PLOTS
    # ============================================================
    colors = {
        "Option A (idealised)": "magenta",
        "Option B (realistic)": "darkorange",
    }

    def save_fig(fig, stem):
        png, pdf = f"{stem}.png", f"{stem}.pdf"
        fig.savefig(png, dpi=200, bbox_inches="tight")
        fig.savefig(pdf, bbox_inches="tight")
        plt.close(fig)
        print(f"    saved {png} / {pdf}")

    print(f"\n  Writing separate figures (prefix {PFX}_nn_)...")

    # ---- 1. Training curves ----
    fig, ax = plt.subplots(figsize=(8, 6))
    for n, r in results.items():
        c = colors[n]
        ax.semilogy(r["train_loss"], color=c, alpha=0.7, label=f"{n} (train)")
        ax.semilogy(r["val_loss"],   color=c, alpha=0.7, linestyle="--")
    ax.set_xlabel("Epoch"); ax.set_ylabel("MSE")
    ax.set_title(f"Training Convergence ({PFX})")
    ax.legend(fontsize=8); ax.grid(True, alpha=0.3)
    save_fig(fig, f"{PFX}_nn_1_training")

    # ---- 2a-2d. Energy spectra ----
    bins = np.linspace(0, 12, 80)

    def spectrum_vs(stem, label, data, color, linestyle="-"):
        fig, ax = plt.subplots(figsize=(8, 6))
        ax.hist(y_te, bins=bins, histtype="step", color="black", linewidth=2.5,
                label=f"True <{np.mean(y_te):.2f}>")
        ax.hist(data, bins=bins, histtype="step", color=color, linewidth=1.8,
                linestyle=linestyle, label=f"{label} <{np.mean(data):.2f}>")
        ax.set_xlabel("En [MeV]"); ax.set_ylabel("Counts")
        ax.set_title(f"Energy Spectrum ({PFX}): True vs {label}")
        ax.legend(fontsize=9); ax.grid(True, alpha=0.3)
        save_fig(fig, stem)

    spectrum_vs(f"{PFX}_nn_2a_spectrum_angle",
                "Ep/cos²θ (angle)", Ea_te, "blue")
    spectrum_vs(f"{PFX}_nn_2b_spectrum_track",
                "2aR^b (track length)", Et_te, "red", linestyle="--")
    spectrum_vs(f"{PFX}_nn_2c_spectrum_idealised",
                "Option A (idealised)", results["Option A (idealised)"]["pred"],
                colors["Option A (idealised)"])
    spectrum_vs(f"{PFX}_nn_2d_spectrum_realistic",
                "Option B (realistic)", results["Option B (realistic)"]["pred"],
                colors["Option B (realistic)"])

    # ---- 3. Scatter — Option B ----
    fig, ax = plt.subplots(figsize=(8, 6))
    r = results["Option B (realistic)"]
    ax.scatter(r["y_test"], r["pred"], s=3, alpha=0.3, color="darkorange")
    ax.plot([0,12],[0,12],"r--", linewidth=1.5)
    ax.set_xlabel("En,true [MeV]"); ax.set_ylabel("En,pred [MeV]")
    ax.set_title(f"Option B (realistic) [{PFX}] - Corr = {r['corr']:.4f}")
    ax.set_xlim(0,12); ax.set_ylim(0,12); ax.grid(True, alpha=0.3)
    save_fig(fig, f"{PFX}_nn_3_scatter_B")

    # ---- 4. Residuals ----
    fig, ax = plt.subplots(figsize=(8, 6))
    bres = np.linspace(-5, 5, 80)
    ax.hist(Ea_te - y_te, bins=bres, histtype="step", color="blue", linewidth=1.5,
            label=f"Ep/cos²θ (σ={np.std(Ea_te-y_te):.2f})")
    for n, r in results.items():
        ax.hist(r["residual"], bins=bres, histtype="step", color=colors[n],
                linewidth=1.5, label=f"{n} (σ={np.std(r['residual']):.2f})")
    ax.axvline(0, color="gray", alpha=0.5)
    ax.set_xlabel("En,pred - En,true [MeV]"); ax.set_ylabel("Counts")
    ax.set_title(f"Residuals ({PFX})"); ax.legend(fontsize=8); ax.grid(True, alpha=0.3)
    save_fig(fig, f"{PFX}_nn_4_residuals")

    # ---- 5. Resolution vs energy — A vs B ----
    fig, ax = plt.subplots(figsize=(8, 6))
    eb = np.linspace(0.5, 10, 20); bc = 0.5*(eb[:-1]+eb[1:])
    for n in ["Option A (idealised)", "Option B (realistic)"]:
        r = results[n]
        rel = []
        for i in range(len(eb)-1):
            mm = (r["y_test"]>=eb[i]) & (r["y_test"]<eb[i+1])
            rel.append(np.std(r["residual"][mm])/bc[i] if mm.sum()>5 else np.nan)
        ax.plot(bc, rel, "-o", color=colors[n], markersize=4, label=n)
    ax.set_xlabel("En,true [MeV]"); ax.set_ylabel("σ(En)/En")
    ax.set_title(f"Energy Resolution ({PFX}): A vs B")
    ax.set_ylim(0, 1.0); ax.legend(); ax.grid(True, alpha=0.3)
    save_fig(fig, f"{PFX}_nn_5_resolution")

    # ---- 7a-7d. dE/E vs E_true — fractional bias ----
    e_edges = np.linspace(0, 12, 25)
    e_cent  = 0.5 * (e_edges[:-1] + e_edges[1:])

    def dE_vs_E(stem, label, dE, E, cmap, profile_color):
        E_safe  = np.where(E > 1e-6, E, np.nan)
        dE_frac = 100.0 * dE / E_safe
        fig, ax = plt.subplots(figsize=(8, 6))
        good = np.isfinite(dE_frac)
        h = ax.hist2d(E[good], dE_frac[good], bins=[60, 60],
                      range=[[0, 12], [-100, 150]], cmap=cmap, cmin=1)
        cb = fig.colorbar(h[3], ax=ax); cb.set_label("Events")
        prof, perr = [], []
        for i in range(len(e_edges) - 1):
            mm = (E >= e_edges[i]) & (E < e_edges[i + 1]) & good
            if mm.sum() > 5:
                prof.append(np.mean(dE_frac[mm])); perr.append(np.std(dE_frac[mm]))
            else:
                prof.append(np.nan); perr.append(np.nan)
        prof = np.array(prof); perr = np.array(perr)
        ax.errorbar(e_cent, prof, yerr=perr, fmt="-o", color=profile_color,
                    markersize=4, linewidth=1.5, capsize=2,
                    label="mean ΔE/E ± σ")
        ax.axhline(0, color="black", linewidth=1.5, linestyle="--")
        ax.set_xlabel("En,true [MeV]")
        ax.set_ylabel("ΔE / En,true  [%]")
        ax.set_title(f"Fractional energy bias ({PFX}): {label}")
        ax.set_xlim(0, 12); ax.set_ylim(-100, 150)
        ax.legend(fontsize=9, loc="upper right"); ax.grid(True, alpha=0.3)
        save_fig(fig, stem)

    dE_vs_E(f"{PFX}_nn_7a_dEvsE_angle",
            "Ep/cos²θ (angle)", Ea_te - y_te, y_te, "Blues", "navy")
    dE_vs_E(f"{PFX}_nn_7b_dEvsE_track",
            "2aR^b (track length)", Et_te - y_te, y_te, "Reds", "darkred")
    rA = results["Option A (idealised)"]
    dE_vs_E(f"{PFX}_nn_7c_dEvsE_idealised",
            "Option A (idealised)", rA["residual"], rA["y_test"], "RdPu", "purple")
    rB = results["Option B (realistic)"]
    dE_vs_E(f"{PFX}_nn_7d_dEvsE_realistic",
            "Option B (realistic)", rB["residual"], rB["y_test"], "Oranges", "saddlebrown")

    # ---- 6. Bias bar ----
    fig, ax = plt.subplots(figsize=(8, 6))
    tm = np.mean(y_te)
    methods = ["Ep/cos²θ", "2aR^b"]
    means   = [np.mean(Ea_te), np.mean(Et_te)]
    cbar    = ["blue", "red"]
    for n, r in results.items():
        methods.append(n.split(" (")[0])
        means.append(np.mean(r["pred"]))
        cbar.append(colors[n])
    sh = [(mv-tm)/tm*100 for mv in means]
    bars = ax.bar(methods, sh, color=cbar, alpha=0.7, edgecolor="black")
    ax.axhline(0, color="black", linewidth=2)
    ax.set_ylabel("Shift [%]"); ax.set_title(f"Bias [{PFX}] (true = {tm:.2f} MeV)")
    plt.setp(ax.get_xticklabels(), rotation=25, ha="right", fontsize=9)
    ax.grid(True, alpha=0.3, axis="y")
    for b, v in zip(bars, sh):
        yp = b.get_height() + (0.3 if b.get_height()>=0 else -1.2)
        ax.text(b.get_x()+b.get_width()/2, yp, f"{v:+.1f}%",
                ha="center", fontsize=9, fontweight="bold")
    save_fig(fig, f"{PFX}_nn_6_bias")

    # ============================================================
    # SUMMARY
    # ============================================================
    print(f"\n{'='*78}")
    print(f"  OPTION A vs OPTION B SUMMARY  [{cfg['mode'].upper()} configuration]")
    print(f"{'='*78}")
    print(f"  {'Method':<26s}{'Feat':>5s}{'Mean':>8s}{'Shift':>8s}{'RMSE':>8s}{'Corr':>8s}")
    print(f"  {'-'*26}{'-'*5}{'-'*8}{'-'*8}{'-'*8}{'-'*8}")
    print(f"  {'True (Geant4)':<26s}{'--':>5s}{tm:>8.3f}{'--':>8s}{'--':>8s}{'--':>8s}")
    print(f"  {'Ep/cos²θ':<26s}{'2':>5s}{np.mean(Ea_te):>8.3f}"
          f"{(np.mean(Ea_te)-tm)/tm*100:>+7.1f}%"
          f"{np.sqrt(np.mean((Ea_te-y_te)**2)):>8.3f}{'--':>8s}")
    print(f"  {'2aR^b':<26s}{'1':>5s}{np.mean(Et_te):>8.3f}"
          f"{(np.mean(Et_te)-tm)/tm*100:>+7.1f}%"
          f"{np.sqrt(np.mean((Et_te-y_te)**2)):>8.3f}{'--':>8s}")
    for n, r in results.items():
        mn = np.mean(r["pred"])
        print(f"  {'NN '+n:<26s}{len(r['features']):>5d}{mn:>8.3f}"
              f"{(mn-tm)/tm*100:>+7.1f}%"
              f"{r['rmse']:>8.3f}{r['corr']:>8.4f}")
    if cfg["mode"] == "dual":
        print(f"\n  Calibration constants used in Option B (layer-aware):")
        print(f"    NIT   : {K_GRAINS_PER_MEV['NIT']:.0f} grains / MeV deposited")
        print(f"    OPERA : {K_GRAINS_PER_MEV['OPERA']:.0f} grains / MeV deposited")
    else:
        print(f"\n  Calibration constant used in Option B ({cfg['emulsion']}):")
        print(f"    {cfg['emulsion']:<6s}: {K_GRAINS_PER_MEV[cfg['emulsion']]:.0f} grains / MeV deposited")
    print(f"  Grain count drawn from Poisson(k * Edep) - discretised + shot noise")
    print(f"{'='*78}\n")

    # ============================================================
    # ENERGY RESOLUTION EXPORT (for abstract) — Option B realistic
    # ============================================================
    rB     = results["Option B (realistic)"]
    yt_B   = rB["y_test"]
    pred_B = rB["pred"]
    res_B  = rB["residual"]

    out_csv = f"{PFX}_nn_testpred_B.csv"
    np.savetxt(out_csv, np.column_stack([yt_B, pred_B, res_B]),
               delimiter=",", header="En_true_MeV,En_pred_MeV,residual_MeV",
               comments="")
    print(f"\n  [resolution] saved -> {out_csv}  (N_test = {len(yt_B)})")

    edges = np.array([1, 2, 3, 4, 5, 6, 7, 8])
    print("  [resolution] sigma(E)/E per true-energy bin (Option B):")
    core = []
    for lo, hi in zip(edges[:-1], edges[1:]):
        mm = (yt_B >= lo) & (yt_B < hi)
        if mm.sum() > 5:
            sig = np.std(res_B[mm]); ctr = 0.5 * (lo + hi); rel = sig / ctr
            if lo < 5:
                core.append(rel)
            print(f"      {lo:>2d}-{hi:<2d} MeV : N={mm.sum():4d}  "
                  f"sigma={sig:5.2f} MeV  sigma/E={100*rel:5.1f}%")

    print(f"\n  [resolution] SUMMARY (Option B, {PFX}):")
    print(f"      absolute sigma (spread)   = {np.std(res_B):.2f} MeV")
    print(f"      sigma / <E_true>          = {100*np.std(res_B)/np.mean(yt_B):.1f} %")
    print(f"      mean sigma/E over 1-5 MeV = {100*np.mean(core):.1f} %\n")

    # ============================================================
    # RESOLUTION COMPARISON: angle vs track vs NN Option B
    # ============================================================
    yt = y_te
    methods_res = {
        "Angle  Ep/cos2theta": Ea_te - yt,
        "Track  2aR^b":        Et_te - yt,
        "NN     Option B":     results["Option B (realistic)"]["residual"],
    }
    edges = np.arange(1, 9)
    print("\n" + "=" * 60)
    print(f"  RESOLUTION COMPARISON   sigma(E)/E   [{PFX}]")
    print("=" * 60)
    for mlabel, mres in methods_res.items():
        core = []
        print(f"\n  {mlabel}:")
        for lo, hi in zip(edges[:-1], edges[1:]):
            mm = (yt >= lo) & (yt < hi)
            if mm.sum() > 5:
                ctr = 0.5 * (lo + hi); rel = np.std(mres[mm]) / ctr
                if lo < 5:
                    core.append(rel)
                print(f"      {lo}-{hi} MeV : sigma/E = {100*rel:5.1f}%")
        cm = 100 * np.mean(core) if core else float("nan")
        print(f"    -> mean sigma/E (1-5 MeV) = {cm:5.1f}%   "
              f"| absolute sigma = {np.std(mres):.2f} MeV   "
              f"| sigma/<E> = {100*np.std(mres)/np.mean(yt):.1f}%")
    print("=" * 60 + "\n")

    # ============================================================
    # GAUSSIAN RESOLUTION FIT — Option B (solid core sigma)
    # ============================================================
    frac_B = res_B / yt_B

    def core_gauss_fit(x, nsig=2.5, iters=6):
        mu    = np.median(x)
        sigma = 1.4826 * np.median(np.abs(x - mu))   # robust MAD start
        ncore = len(x)
        for _ in range(iters):
            sel = np.abs(x - mu) < nsig * sigma
            if sel.sum() < 10:
                break
            mu, sigma = norm.fit(x[sel]); ncore = int(sel.sum())
        return mu, sigma, ncore

    mu_a, sig_a, nc_a = core_gauss_fit(res_B)     # absolute  [MeV]
    mu_f, sig_f, nc_f = core_gauss_fit(frac_B)    # fractional = sigma/E

    print(f"  [gauss-fit] Option B resolution ({PFX}):")
    print(f"     absolute   : RMS = {np.std(res_B):.2f} MeV   "
          f"Gaussian core sigma   = {sig_a:.2f} MeV  (core N={nc_a})")
    print(f"     fractional : RMS = {100*np.std(frac_B):.1f}%   "
          f"Gaussian core sigma/E = {100*sig_f:.1f}%  (core N={nc_f})\n")

    fig, (axA, axB) = plt.subplots(1, 2, figsize=(13, 5))
    bA = np.linspace(-3, 3, 60)
    nA, eA, _ = axA.hist(res_B, bins=bA, color="darkorange", alpha=0.5)
    xA = np.linspace(-3, 3, 400)
    axA.plot(xA, len(res_B) * (eA[1]-eA[0]) * norm.pdf(xA, mu_a, sig_a), "k-", lw=2,
             label=f"Gaussian $\\sigma$ = {sig_a:.2f} MeV")
    axA.axvline(0, color="gray", ls="--"); axA.set_xlabel("En,pred - En,true [MeV]")
    axA.set_ylabel("Counts"); axA.set_title("Absolute residual")
    axA.legend(); axA.grid(alpha=0.3)
    bB = np.linspace(-0.6, 0.6, 60)
    nB, eB, _ = axB.hist(frac_B, bins=bB, color="darkorange", alpha=0.5)
    xB = np.linspace(-0.6, 0.6, 400)
    axB.plot(xB, len(frac_B) * (eB[1]-eB[0]) * norm.pdf(xB, mu_f, sig_f), "k-", lw=2,
             label=f"Gaussian $\\sigma/E$ = {100*sig_f:.1f}%")
    axB.axvline(0, color="gray", ls="--"); axB.set_xlabel("(En,pred - En,true)/En,true")
    axB.set_ylabel("Counts"); axB.set_title("Fractional residual")
    axB.legend(); axB.grid(alpha=0.3)
    fig.suptitle(f"{PFX} Option B — Gaussian resolution fit")
    save_fig(fig, f"{PFX}_nn_8_resolution_fit")


if __name__ == "__main__":
    main()
