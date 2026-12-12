// efficiency_NIT.C — Neutron detection efficiency vs TRUE incident neutron energy
// NIT-only detector, Stage-2 tabulated VVER-1200 ex-vessel source.
//
//   Efficiency(E) = N_detected(E) / N_incident(E)
//
//   DENOMINATOR  N_incident : ALL incident neutrons (hBeamEnergy), by true energy
//   NUMERATOR    N_detected : neutrons passing the detection cuts
//                             (Ep > 0.1 MeV AND track length >= 15 um),
//                             binned by the SAME true neutron energy En_true
//
// Both histograms use identical binning (numerator cloned from hBeamEnergy),
// so the ratio is valid bin-by-bin. Binomial errors via TH1::Divide(..., "B").
//
// Usage:
//   root -l -q 'efficiency_NIT.C("EMULSION_output.root")'

void efficiency_NIT(const char* fname = "EMULSION_output.root")
{
    TFile* f = TFile::Open(fname);
    if (!f || f->IsZombie()) { printf("Cannot open file!\n"); return; }

    TTree* tree = (TTree*)f->Get("EMULSION");
    if (!tree) { printf("Cannot find EMULSION tree!\n"); return; }

    gStyle->SetOptStat(0);
    gStyle->SetPadGridX(true);
    gStyle->SetPadGridY(true);

    // ---- detection cut: SAME selection as the NN analysis ----
    //   Ep > 0.1 MeV          : recoil proton above the noise floor
    //   track length >= 15 um : minimum measurable track (stored in mm -> *1000)
    // (To make it a pure track-length efficiency, drop the "Ep>0.1 &&" part.)
    const char* detCut = "Ep>0.1 && TrackLength*1000>=15";

    // =========================================================
    // DENOMINATOR : all incident neutrons (true energy)
    // =========================================================
    TH1* hBeam = (TH1*)f->Get("hBeamEnergy");
    if (!hBeam) { printf("hBeamEnergy histogram not found in file!\n"); return; }

    // =========================================================
    // NUMERATOR : detected neutrons (passing cuts) — SAME binning
    // =========================================================
    TH1* hDet = (TH1*)hBeam->Clone("hDet");
    hDet->Reset();                                    // start empty
    tree->Draw("En_true >> hDet", detCut, "goff");   // fill detected, by true energy

    // =========================================================
    // Rebin both identically for adequate per-bin statistics
    // =========================================================
    const int rebin = 5;                             // <-- adjust granularity here
    TH1* hTot = (TH1*)hBeam->Clone("hTot");
    hTot->Rebin(rebin);
    hDet->Rebin(rebin);

    // =========================================================
    // EFFICIENCY = detected / incident, with binomial errors
    // =========================================================
    TH1* hEff = (TH1*)hDet->Clone("hEff");
    hEff->Divide(hDet, hTot, 1.0, 1.0, "B");         // "B" = binomial uncertainties

    hEff->SetTitle("Neutron Detection Efficiency;"
                   "E_{n,true} [MeV];Efficiency  (N_{det}/N_{inc})");
    hEff->SetLineColor(kBlue+1);
    hEff->SetMarkerColor(kBlue+1);
    hEff->SetMarkerStyle(20);
    hEff->SetMarkerSize(0.8);
    hEff->SetLineWidth(2);
    hEff->GetXaxis()->SetRangeUser(0, 10);

    TCanvas* c = new TCanvas("cEff", "Detection Efficiency", 800, 600);
    c->SetLeftMargin(0.15);
    c->SetBottomMargin(0.13);
    hEff->Draw("E1");
    // c->SetLogy();   // <-- enable if the efficiency spans several decades
    c->Update();
    c->SaveAs("NIT_efficiency.png");

    // =========================================================
    // Overall (energy-integrated) efficiency + per-bin table
    // =========================================================
    double nInc   = hTot->Integral();
    double nDet   = hDet->Integral();
    double effAll = (nInc > 0) ? nDet / nInc : 0.0;
    double effErr = (nInc > 0) ? std::sqrt(effAll * (1.0 - effAll) / nInc) : 0.0;

    printf("\n==========================================================\n");
    printf("  NEUTRON DETECTION EFFICIENCY  (NIT-only)\n");
    printf("  Detection cut: Ep>0.1 MeV AND track length >= 15 um\n");
    printf("==========================================================\n");
    printf("  Incident neutrons (all)   : %.0f\n", nInc);
    printf("  Detected neutrons (cuts)  : %.0f\n", nDet);
    printf("  Overall efficiency        : %.4e  +/- %.1e\n", effAll, effErr);
    printf("----------------------------------------------------------\n");
    printf("   E_low   E_high      efficiency     +/- error\n");
    for (int i = 1; i <= hEff->GetNbinsX(); ++i) {
        double e1 = hEff->GetXaxis()->GetBinLowEdge(i);
        double e2 = hEff->GetXaxis()->GetBinUpEdge(i);
        if (e2 <= 0.0 || e1 >= 10.0) continue;
        if (hTot->GetBinContent(i) <= 0) continue;
        printf("  %6.2f  %6.2f      %.4e     %.1e\n",
               e1, e2, hEff->GetBinContent(i), hEff->GetBinError(i));
    }
    printf("==========================================================\n\n");
    printf("  Saved: NIT_efficiency.png\n\n");
}
