// =====================================================================
//  Builds the P4 (256x128) LED box in SOLIDWORKS via the API.
//  Compile + run with build_solidworks.ps1. All values in mm.
//  Output: SolidWorks\*.SLDPRT + .STEP + .STL (full and left/right halves)
// =====================================================================
using System;
using System.Collections.Generic;
using System.IO;
using SolidWorks.Interop.sldworks;

class BuildP4Box
{
    // ---------- LED module ----------
    const int nx = 1, ny = 1;
    const double modW = 256, modH = 128;
    const double modTh = 15 + 0.3; // measured 15 (back edge of module plastic -> LED face) + print clearance
    const double fit = 0.6;        // PETG corners can warp: 0.6 per side, plus corner reliefs and a lead-in chamfer
    const double cornerR = 6;      // rounded outer corners: sharp corners lift first
    // ---------- box ----------
    const double wall = 4, backTh = 2.4, elecDepth = 36, ledgeW = 4, ledgeTh = 3;
    // ---------- bezel ----------
    const double bezelTh = 3, bezelLip = 0.6;   // 3 mm: a 2 mm frame warped badly in PETG
    const double screwPilot = 1.8, screwClear = 2.4, screwDepth = 10, bezelSplitX = 30;
    // ---------- LOLIN NodeMCU V3: mounted component side DOWN, header pins toward the viewer ----------
    const double mcuL = 58, mcuW = 31, mcuPcb = 1.6;
    const double mcuDx = 52, mcuDy = 26;   // user: "around right"; pilots are slotted
    const double mcuSlot = 0.5;             // +/- adjustment along the board
    const double mcuSH = 6, mcuPilot = 2.2, mcuWallGap = 1.5, mcuTopGap = 12;
    static bool usbOpening = false;        // closed wall: update the clock over WiFi (OTA)
    const double usbW = 12, usbH = 8, usbZOff = 1.5;
    // ---------- DC jack ----------
    // DC022A panel jack: 11.5 mm thread, 13.7 mm flange, M12 nut (a DC099 would need 11.2 instead)
    const double dcD = 12, dcY = -28, dcZOff = 0;
    // ---------- light sensor: thegioiic IC3032, LM393 4-pin, 32 x 14 mm (or bare GL5528) ----------
    // Edge cradle: does not use the board's screw hole, clears the solder joints underneath.
    // Two rails carry the long edges, guides + stops locate it, a zip tie holds it down.
    const double lsX = 30;                 // centre; leaves ~29 mm to the NodeMCU for wire bends and fingers
    const double lsPostH = 8;              // underside of the board above the back panel
    const double lsBoardW = 14, lsBoardL = 32, lsSideClr = 0.4, lsEndClr = 2;
    const double lsRest = 2, lsGuideT = 2, lsGuideUp = 2; // edge support, guide thickness, guide above PCB
    const double lsTieD = 6;               // zip-tie windows through both rails: 45 degree diamond, no flat roof to sag
    const double lsPcb = 1.6, lsAxis = 2.5; // LDR axis above the PCB (legs can be bent to suit)
    const double ldrPocketD = 6, ldrPocketDepth = 2.8, ldrWindowD = 4.5;
    // ---------- strain relief: zip-tie anchors on the back panel (wire lies on top, tie passes through the tunnel) ----------
    const double anLen = 10, anWid = 8, anH = 9, anTieD = 6, anFloor = 1;   // tunnel is a 45 degree diamond: prints without sagging
    static double[][] anchorsY = { new[] { lsX, -2.0 } };                          // wires run along Y: light sensor
    static double[][] anchorsX = { new[] { 85.0, 8.0 }, new[] { 90.0, dcY } };     // wires run along X: NodeMCU bundle, DC jack
    const double bed = 256;                // printer bed, for the size check
    // ---------- split ribs ----------
    const double ribTh = 5, ribH = 18, ribSeg = 24, boltD = 3.4;

    // ---------- derived ----------
    static double cavW = nx * modW + 2 * fit, cavH = ny * modH + 2 * fit;
    static double outW = cavW + 2 * wall, outH = cavH + 2 * wall;
    static double zLedge = backTh + elecDepth;
    static double H = zLedge + modTh;
    static double mcuX = cavW / 2 - mcuWallGap - mcuL / 2;
    static double mcuY = cavH / 2 - mcuTopGap - mcuW / 2;
    static double usbZ = backTh + mcuSH - usbZOff;   // USB hangs below the flipped PCB
    static double dcZ = backTh + elecDepth / 2 + dcZOff;

    static SldWorks sw;
    static MathUtility mu;
    static ModelDoc2 doc;
    static Feature front, top, right;
    static Dictionary<string, Feature> planes;
    static MathTransform xf;
    static string outDir, last = "start";
    const string tpl = @"C:\ProgramData\SOLIDWORKS\SOLIDWORKS 2021\templates\Part.PRTDOT";

    static double mm(double v) { return v / 1000.0; }

    static void NewPart()
    {
        doc = (ModelDoc2)sw.NewDocument(tpl, 0, 0, 0);
        if (doc == null) throw new Exception("NewDocument failed");
        doc.SketchManager.AddToDB = true;
        doc.SketchManager.DisplayWhenAdded = false;
        var list = new List<Feature>();
        var f = (Feature)doc.FirstFeature();
        while (f != null) { if (f.GetTypeName2() == "RefPlane") list.Add(f); f = (Feature)f.GetNextFeature(); }
        front = list[0]; top = list[1]; right = list[2];
        planes = new Dictionary<string, Feature>();
    }

    // Offset plane from Front ('z'), Top ('y') or Right ('x'); direction verified.
    static Feature Plane(char axis, double dist)
    {
        string key = axis + dist.ToString("F4");
        if (planes.ContainsKey(key)) return planes[key];
        Feature b = axis == 'z' ? front : axis == 'y' ? top : right;
        if (Math.Abs(dist) < 1e-9) return b;
        int idx = axis == 'z' ? 11 : axis == 'y' ? 10 : 9;
        foreach (int opt in new[] { 8, 8 + 256 })
        {
            doc.ClearSelection2(true);
            b.Select2(false, 0);
            object rp = doc.FeatureManager.InsertRefPlane(opt, mm(Math.Abs(dist)), 0, 0, 0, 0);
            if (rp == null) throw new Exception("InsertRefPlane failed");
            var t = (double[])((RefPlane)rp).Transform.ArrayData;
            Feature pf = (Feature)doc.FeatureByPositionReverse(0);
            if (Math.Abs(t[idx] * 1000 - dist) < 0.01) { planes[key] = pf; return pf; }
            doc.ClearSelection2(true); pf.Select2(false, 0); doc.EditDelete();
        }
        throw new Exception("Could not place plane " + key);
    }

    static void StartSketch(Feature plane)
    {
        doc.ClearSelection2(true);
        plane.Select2(false, 0);
        doc.SketchManager.InsertSketch(true);
        xf = ((Sketch)doc.SketchManager.ActiveSketch).ModelToSketchTransform;
    }
    static double[] S(double x, double y, double z)
    {
        var p = (MathPoint)mu.CreatePoint(new double[] { mm(x), mm(y), mm(z) });
        return (double[])((MathPoint)p.MultiplyTransform(xf)).ArrayData;
    }
    // SOLIDWORKS' rectangle/slot tools fail on narrow (2-3 mm) shapes here, so draw plain lines
    static void Rect(double cx, double cy, double cz, double kx, double ky, double kz)
    {
        var c = S(cx, cy, cz); var k = S(kx, ky, kz);
        double dx = k[0] - c[0], dy = k[1] - c[1];
        double[] px = { c[0] - dx, c[0] + dx, c[0] + dx, c[0] - dx }, py = { c[1] - dy, c[1] - dy, c[1] + dy, c[1] + dy };
        for (int i = 0; i < 4; i++)
        {
            int j = (i + 1) % 4;
            if (doc.SketchManager.CreateLine(px[i], py[i], 0, px[j], py[j], 0) == null) throw new Exception("line failed");
        }
    }
    // rectangle with rounded corners (3-point arcs, so the sketch orientation does not matter)
    static void RoundRect(double hw, double hh, double z, double r)
    {
        double k = r * (1 - Math.Sqrt(0.5));
        foreach (int sx in new[] { -1, 1 }) foreach (int sy in new[] { -1, 1 })
        {
            var a = S(sx * hw, sy * (hh - r), z); var b = S(sx * (hw - r), sy * hh, z); var m = S(sx * (hw - k), sy * (hh - k), z);
            if (doc.SketchManager.Create3PointArc(a[0], a[1], 0, b[0], b[1], 0, m[0], m[1], 0) == null) throw new Exception("arc failed");
        }
        foreach (int s in new[] { -1, 1 })
        {
            Line(s * hw, -(hh - r), s * hw, hh - r, z);
            Line(-(hw - r), s * hh, hw - r, s * hh, z);
        }
    }
    // square turned 45 degrees (corner-to-corner size d) in a plane normal to X or Y: a tunnel with no flat roof
    static void Diamond(double x, double y, double z, double d, char normal)
    {
        double h = d / 2;
        double[][] p = normal == 'x'
            ? new[] { new[] { x, y - h, z }, new[] { x, y, z + h }, new[] { x, y + h, z }, new[] { x, y, z - h } }
            : new[] { new[] { x - h, y, z }, new[] { x, y, z + h }, new[] { x + h, y, z }, new[] { x, y, z - h } };
        for (int i = 0; i < 4; i++)
        {
            var a = S(p[i][0], p[i][1], p[i][2]); var b = S(p[(i + 1) % 4][0], p[(i + 1) % 4][1], p[(i + 1) % 4][2]);
            if (doc.SketchManager.CreateLine(a[0], a[1], 0, b[0], b[1], 0) == null) throw new Exception("diamond failed");
        }
    }
    static void Line(double x1, double y1, double x2, double y2, double z)
    {
        var a = S(x1, y1, z); var b = S(x2, y2, z);
        if (doc.SketchManager.CreateLine(a[0], a[1], 0, b[0], b[1], 0) == null) throw new Exception("line failed");
    }
    static void Circle(double x, double y, double z, double d)
    {
        var a = S(x, y, z);
        if (doc.SketchManager.CreateCircleByRadius(a[0], a[1], 0, mm(d / 2)) == null) throw new Exception("circle failed");
    }
    static void Slot(double x1, double y1, double x2, double y2, double z, double w)
    {
        var a = S(x1, y1, z); var b = S(x2, y2, z);
        if (doc.SketchManager.CreateSketchSlot(0, 0, mm(w), a[0], a[1], 0, b[0], b[1], 0, 0, 0, 0, 1, false) == null)
            throw new Exception("slot failed");
    }
    static void SlotZ(double x, double y, double z1, double z2, double w)
    {
        var a = S(x, y, z1); var b = S(x, y, z2);
        if (doc.SketchManager.CreateSketchSlot(0, 0, mm(w), a[0], a[1], 0, b[0], b[1], 0, 0, 0, 0, 1, false) == null)
            throw new Exception("slot failed");
    }
    static void EndSketch()
    {
        doc.SketchManager.InsertSketch(true);
        var sk = (Feature)doc.FeatureByPositionReverse(0);
        doc.ClearSelection2(true);
        sk.Select2(false, 0);
    }
    // mid-plane end condition (6) -> independent of plane normal direction
    static Feature Boss(double depth, string name)
    {
        var f = doc.FeatureManager.FeatureExtrusion3(true, false, false, 6, 0, mm(depth), 0,
            false, false, false, false, 0, 0, false, false, false, false, true, true, true, 0, 0, false);
        if (f == null) throw new Exception("Boss failed: " + name);
        f.Name = name; last = name; return f;
    }
    // mid-plane extrude/cut with an inward draft on both sides (used for 45 degree chamfers)
    static Feature BossDraft(double depth, double ang, string name)
    {
        var f = doc.FeatureManager.FeatureExtrusion3(true, false, false, 6, 0, mm(depth), 0,
            true, false, false, false, ang * Math.PI / 180, 0, false, false, false, false, true, true, true, 0, 0, false);
        if (f == null) throw new Exception("Boss failed: " + name);
        f.Name = name; last = name; return f;
    }
    static Feature CutDraft(double depth, double ang, string name)
    {
        var f = doc.FeatureManager.FeatureCut4(true, false, false, 6, 0, mm(depth), 0,
            true, false, false, false, ang * Math.PI / 180, 0, false, false, false, false, false, true, true,
            false, false, false, 0, 0, false, false);
        if (f == null) throw new Exception("Cut failed: " + name);
        f.Name = name; last = name; return f;
    }
    static Feature Cut(double depth, string name)
    {
        var f = doc.FeatureManager.FeatureCut4(true, false, false, 6, 0, mm(depth), 0,
            false, false, false, false, 0, 0, false, false, false, false, false, true, true,
            false, false, false, 0, 0, false, false);
        if (f == null) throw new Exception("Cut failed: " + name);
        f.Name = name; last = name; return f;
    }
    static void SaveCopy(string name)
    {
        foreach (var ext in new[] { "SLDPRT", "STEP", "STL" })
        {
            int e = doc.SaveAs3(Path.Combine(outDir, name + "." + ext), 0, 3); // silent + copy
            if (e != 0) Console.WriteLine("  warning: save " + name + "." + ext + " -> " + e);
        }
    }
    static void HidePlanes()
    {
        foreach (var p in planes.Values) { doc.ClearSelection2(true); p.Select2(false, 0); doc.BlankRefGeom(); }
        doc.ClearSelection2(true);
        doc.ShowNamedView2("*Isometric", 7);
        doc.ViewZoomtofit2();
    }
    static void Report(string label)
    {
        HidePlanes();
        doc.ForceRebuild3(false);
        var b = (double[])((PartDoc)doc).GetPartBox(true);
        double v = doc.Extension.CreateMassProperty().Volume * 1e9;
        Console.WriteLine("{0,-12} X {1:F1}..{2:F1}  Y {3:F1}..{4:F1}  Z {5:F1}..{6:F1}  vol {7:F0} mm3",
            label, b[0] * 1000, b[3] * 1000, b[1] * 1000, b[4] * 1000, b[2] * 1000, b[5] * 1000, v);
        bool fits = (b[3] - b[0]) * 1000 <= bed && (b[4] - b[1]) * 1000 <= bed && (b[5] - b[2]) * 1000 <= bed;
        Console.WriteLine("             {0} a {1} mm bed", fits ? "fits" : "does NOT fit", bed);
    }
    // keep = -1 keeps x < at, +1 keeps x > at
    static Feature SplitCut(int keep, double at, double h, string name)
    {
        StartSketch(Plane('z', h / 2));
        double cx = at - keep * (outW / 2 + 10);
        Rect(cx, 0, h / 2, cx + outW / 2 + 10, outH / 2 + 10, h / 2);
        EndSketch();
        return Cut(h + 10, name);
    }

    static List<double[]> ScrewPts()
    {
        var pts = new List<double[]>();
        int nsx = 2 * (int)Math.Ceiling(cavW / 160); double Lx = cavW - 20;
        int nsy = Math.Max(2, (int)Math.Ceiling(cavH / 100)); double Ly = cavH - 20;
        for (int i = 0; i < nsx; i++) foreach (int s in new[] { -1, 1 })
            pts.Add(new[] { -Lx / 2 + i * Lx / (nsx - 1), s * (cavH / 2 + wall / 2) });
        // extra pair so the left bezel half is also held next to its seam
        foreach (int s in new[] { -1, 1 }) pts.Add(new[] { bezelSplitX - 9, s * (cavH / 2 + wall / 2) });
        for (int j = 0; j < nsy; j++) foreach (int s in new[] { -1, 1 })
            pts.Add(new[] { s * (cavW / 2 + wall / 2), -Ly / 2 + j * Ly / (nsy - 1) });
        return pts;
    }

    static void BuildShell()
    {
        double[] ribYs = { -(cavH / 2 - ribSeg / 2), 0, cavH / 2 - ribSeg / 2 };
        double[] keyXs = { -60, 60 };
        double z;
        NewPart();

        StartSketch(Plane('z', H / 2)); RoundRect(outW / 2, outH / 2, H / 2, cornerR); EndSketch();
        Boss(H, "Body");

        StartSketch(Plane('z', H)); Rect(0, 0, H, cavW / 2, cavH / 2, H); EndSketch();
        Cut(2 * modTh, "ModulePocket");

        // corner reliefs: a slightly warped or bulging corner no longer stops the panel
        StartSketch(Plane('z', H));
        foreach (int sx in new[] { -1, 1 }) foreach (int sy in new[] { -1, 1 }) Circle(sx * cavW / 2, sy * cavH / 2, H, 3);
        EndSketch(); Cut(2 * modTh, "PocketCornerReliefs");

        // 1 mm lead-in chamfer at the pocket mouth (hidden under the bezel)
        StartSketch(Plane('z', H)); Rect(0, 0, H, cavW / 2 + 1, cavH / 2 + 1, H); EndSketch();
        CutDraft(2, 45, "PocketLeadIn");

        StartSketch(Plane('z', zLedge)); Rect(0, 0, zLedge, cavW / 2 - ledgeW, cavH / 2 - ledgeW, zLedge); EndSketch();
        Cut(2 * ledgeTh, "LedgeOpening");

        double zc = (backTh + zLedge - ledgeTh) / 2;
        StartSketch(Plane('z', zc)); Rect(0, 0, zc, cavW / 2, cavH / 2, zc); EndSketch();
        Cut(zLedge - ledgeTh - backTh, "ElectronicsCavity");

        // 45 degree slope under the ledge so the shell prints without supports
        double zu = zLedge - ledgeTh;
        StartSketch(Plane('z', zu));
        Rect(0, 0, zu, cavW / 2 + 2, cavH / 2 + 2, zu);   // outer edge stays inside the wall and its rounded corners
        Rect(0, 0, zu, cavW / 2 - ledgeW, cavH / 2 - ledgeW, zu);
        EndSketch(); BossDraft(2 * (ledgeTh - 0.1), 45, "LedgeSupportSlope");

        // open the right-hand ledge over the NodeMCU: straight screwdriver access, board drops straight in
        double nz = zLedge - ledgeTh / 2, nx0 = cavW / 2 - ledgeW - 1;
        StartSketch(Plane('z', nz)); Rect((nx0 + cavW / 2) / 2, mcuY, nz, cavW / 2, mcuY + mcuW / 2 + 1.5, nz); EndSketch();
        Cut(2 * (nz - (zLedge - 2 * ledgeTh - 1)), "NodeMCU_LedgeNotch");   // also clears the slope below

        z = backTh + mcuSH / 2;
        StartSketch(Plane('z', z));
        foreach (int sx in new[] { -1, 1 }) foreach (int sy in new[] { -1, 1 })
            Circle(mcuX + sx * mcuDx / 2, mcuY + sy * mcuDy / 2, z, 6);
        EndSketch(); Boss(mcuSH, "NodeMCU_Standoffs");

        z = backTh + mcuSH;
        StartSketch(Plane('z', z));
        foreach (int sx in new[] { -1, 1 }) foreach (int sy in new[] { -1, 1 })
            Rect(mcuX + sx * mcuDx / 2, mcuY + sy * mcuDy / 2, z, mcuX + sx * mcuDx / 2 + mcuSlot + mcuPilot / 2, mcuY + sy * mcuDy / 2 + mcuPilot / 2, z);
        EndSketch(); Cut(2 * (mcuSH - 1), "NodeMCU_Pilots");

        z = backTh + ribH / 2;
        StartSketch(Plane('z', z));
        foreach (double yc in ribYs) Rect(0, yc, z, ribTh, yc + ribSeg / 2, z);
        EndSketch(); Boss(ribH, "JoinRibs");

        z = backTh + 2;
        StartSketch(Plane('z', z));
        foreach (double kx in keyXs) Rect(kx, 4.5, z, kx + 8.5, 17.5, z);
        EndSketch(); Boss(4, "KeyholeBosses");

        StartSketch(Plane('z', z));
        foreach (double kx in keyXs) Circle(kx, 0, z, 9);
        EndSketch(); Cut(2 * z + 2, "KeyholeEntry");

        z = backTh / 2;
        StartSketch(Plane('z', z));
        foreach (double kx in keyXs) Slot(kx, 0, kx, 9, z, 4.5);
        EndSketch(); Cut(backTh + 2, "Keyslots");

        // air slots in the bottom wall (the back sits against the wall when hung); upright slots print without support
        double vy = -(cavH / 2 + wall / 2);
        StartSketch(Plane('y', vy));
        for (double vx = 18; vx <= 90; vx += 9) foreach (int s in new[] { -1, 1 }) SlotZ(s * vx, vy, 9, 29, 3.5);
        EndSketch(); Cut(wall + 2, "BottomAirSlots");

        // warm-air outlets in the top wall: clear of the light sensor and not above the NodeMCU
        StartSketch(Plane('y', -vy));
        for (double vx = 45; vx <= 63; vx += 6) foreach (int s in new[] { -1, 1 }) Rect(s * vx, -vy, 18, s * vx + 1.25, -vy, 28);
        EndSketch(); Cut(wall + 2, "TopAirSlots");

        z = backTh + 1.3;
        StartSketch(Plane('z', z));
        foreach (double kx in keyXs) Slot(kx, 0, kx, 9, z, 9);
        EndSketch(); Cut(2.6, "KeyholeHeadSlots");

        StartSketch(Plane('z', H));
        foreach (var p in ScrewPts()) Circle(p[0], p[1], H, screwPilot);
        EndSketch(); Cut(2 * screwDepth, "BezelScrewPilots");

        // light sensor: edge cradle on the back panel + stepped hole in the top wall
        double gIn = lsBoardW / 2 + lsSideClr, gOut = gIn + lsGuideT, rIn = lsBoardW / 2 - lsRest;
        double yTop = cavH / 2, yStop = yTop - lsBoardL - lsEndClr, yBot = yStop - 2;
        double lsYc = (yTop + yBot) / 2, gH = lsPostH + lsPcb + lsGuideUp;
        z = backTh + lsPostH / 2;
        StartSketch(Plane('z', z));
        foreach (int s in new[] { -1, 1 }) Rect(lsX + s * (rIn + gOut) / 2, lsYc, z, lsX + s * (rIn + gOut) / 2 + (gOut - rIn) / 2, yTop, z);
        EndSketch(); Boss(lsPostH, "LightSensor_Rails");
        z = backTh + gH / 2;
        StartSketch(Plane('z', z));
        foreach (int s in new[] { -1, 1 }) Rect(lsX + s * (gIn + gOut) / 2, lsYc, z, lsX + s * (gIn + gOut) / 2 + lsGuideT / 2, yTop, z);
        EndSketch(); Boss(gH, "LightSensor_Guides");
        double sIn = 5.8;                  // stops stay outside the 4-pin plug
        StartSketch(Plane('z', z));
        foreach (int s in new[] { -1, 1 }) Rect(lsX + s * (sIn + gOut) / 2, (yBot + yStop) / 2, z, lsX + s * (sIn + gOut) / 2 + (gOut - sIn) / 2, yStop, z);
        EndSketch(); Boss(gH, "LightSensor_Stops");
        double tieZ = backTh + 1 + lsTieD / 2;
        StartSketch(Plane('x', lsX));
        foreach (double ty in new[] { yTop - 7.5, yTop - 25.5 }) Diamond(lsX, ty, tieZ, lsTieD, 'x');
        EndSketch(); Cut(2 * gOut + 1, "LightSensor_TieWindows");
        double lsZ = backTh + lsPostH + lsPcb + lsAxis;
        StartSketch(Plane('y', cavH / 2)); Circle(lsX, cavH / 2, lsZ, ldrPocketD); EndSketch();
        Cut(2 * ldrPocketDepth, "LightSensor_Pocket");
        StartSketch(Plane('y', cavH / 2 + wall / 2)); Circle(lsX, cavH / 2 + wall / 2, lsZ, ldrWindowD); EndSketch();
        Cut(wall + 2, "LightSensor_Window");

        z = backTh + anH / 2;
        StartSketch(Plane('z', z));
        foreach (var a in anchorsY) Rect(a[0], a[1], z, a[0] + anWid / 2, a[1] + anLen / 2, z);
        foreach (var a in anchorsX) Rect(a[0], a[1], z, a[0] + anLen / 2, a[1] + anWid / 2, z);
        EndSketch(); Boss(anH, "WireAnchors");
        double az = backTh + anFloor + anTieD / 2; int an = 0;
        foreach (var a in anchorsY)
        {
            StartSketch(Plane('x', a[0])); Diamond(a[0], a[1], az, anTieD, 'x'); EndSketch();
            Cut(anWid + 1, "WireAnchor_Tunnel" + (++an));
        }
        foreach (var a in anchorsX)
        {
            StartSketch(Plane('y', a[1])); Diamond(a[0], a[1], az, anTieD, 'y'); EndSketch();
            Cut(anWid + 1, "WireAnchor_Tunnel" + (++an));
        }

        double xw = outW / 2 - wall / 2;
        StartSketch(Plane('x', xw));
        if (usbOpening) Rect(xw, mcuY, usbZ, xw, mcuY + usbW / 2, usbZ + usbH / 2);
        Circle(xw, dcY, dcZ, dcD);
        EndSketch(); Cut(wall + 2, "DCjack");

        StartSketch(right);
        foreach (double yc in ribYs) foreach (double dy in new[] { -6.0, 6.0 })
            Circle(0, yc + dy, backTh + ribH / 2, boltD);
        EndSketch(); Cut(2 * ribTh + 2, "JoinBolts");

        doc.ClearSelection2(true);
        Report("shell");
        SaveCopy("p4_shell");
        var c = SplitCut(-1, 0, H, "SplitKeepLeft"); Report("shell_left"); SaveCopy("p4_shell_left");
        c.SetSuppression2(0, 2, null);
        c = SplitCut(1, 0, H, "SplitKeepRight"); Report("shell_right"); SaveCopy("p4_shell_right");
        c.SetSuppression2(0, 2, null);
        doc.ForceRebuild3(false);
        doc.SaveAs3(Path.Combine(outDir, "p4_shell.SLDPRT"), 0, 1);
    }

    static void BuildBezel()
    {
        NewPart();
        double z = bezelTh / 2;
        StartSketch(Plane('z', z)); RoundRect(outW / 2, outH / 2, z, cornerR); EndSketch();
        Boss(bezelTh, "BezelPlate");
        StartSketch(Plane('z', z));
        Rect(0, 0, z, nx * modW / 2 - bezelLip, ny * modH / 2 - bezelLip, z);
        foreach (var p in ScrewPts()) Circle(p[0], p[1], z, screwClear);
        EndSketch(); Cut(bezelTh + 2, "Window_Holes");
        doc.ClearSelection2(true);
        Report("bezel");
        SaveCopy("p4_bezel");
        var c = SplitCut(-1, bezelSplitX, bezelTh, "SplitKeepLeft"); Report("bezel_left"); SaveCopy("p4_bezel_left");
        c.SetSuppression2(0, 2, null);
        c = SplitCut(1, bezelSplitX, bezelTh, "SplitKeepRight"); Report("bezel_right"); SaveCopy("p4_bezel_right");
        c.SetSuppression2(0, 2, null);
        doc.ForceRebuild3(false);
        doc.SaveAs3(Path.Combine(outDir, "p4_bezel.SLDPRT"), 0, 1);
    }

    [STAThread]
    static int Main(string[] args)
    {
        try
        {
            outDir = args.Length > 0 ? args[0] : Path.Combine(System.Environment.CurrentDirectory, "SolidWorks");
            Directory.CreateDirectory(outDir);
            Console.WriteLine("Starting SOLIDWORKS...");
            sw = (SldWorks)Activator.CreateInstance(Type.GetTypeFromProgID("SldWorks.Application"));
            sw.Visible = true;
            mu = (MathUtility)sw.GetMathUtility();
            // close only our own previously generated files (so they can be overwritten)
            string[] ours = { "p4_shell.sldprt", "p4_shell_left.sldprt", "p4_shell_right.sldprt",
                              "p4_bezel.sldprt", "p4_bezel_left.sldprt", "p4_bezel_right.sldprt" };
            var docs = (object[])sw.GetDocuments();
            if (docs != null)
                foreach (ModelDoc2 d in docs)
                {
                    string p = d.GetPathName();
                    if (!string.IsNullOrEmpty(p) && Path.GetDirectoryName(p).Equals(outDir, StringComparison.OrdinalIgnoreCase)
                        && Array.IndexOf(ours, Path.GetFileName(p).ToLowerInvariant()) >= 0)
                    {
                        if (d.GetSaveFlag()) throw new Exception("Unsaved changes in " + p + " - save or close it first");
                        sw.CloseDoc(d.GetTitle());
                    }
                }
            BuildShell();
            BuildBezel();
            Console.WriteLine("Outer size: {0} x {1} x {2} mm (with bezel)", outW, outH, H + bezelTh);
            Console.WriteLine("Done -> " + outDir);
            return 0;
        }
        catch (Exception ex)
        {
            Console.WriteLine("ERROR after " + last + ": " + ex);
            try { if (doc != null && string.IsNullOrEmpty(doc.GetPathName())) sw.CloseDoc(doc.GetTitle()); } catch { }
            return 1;
        }
    }
}
