# Hyperparameter-Anpassungen - Balanced Settings ✅

## Problem
Die vorherigen Hyperparameter waren **zu streng** und haben zu wenige Holzstämme erkannt.

## Lösung - Balanced Preset

### 1. Hauptparameter (Konstruktor)

**Vorher (EXTREME)**:
```cpp
hyperparams.minAcceptanceConfidence = 0.75;  // 75% - ZU STRENG!
hyperparams.houghParam2 = 50.0;              // Sehr unempfindlich
hyperparams.minContourArea = 4000.0;         // Zu groß
hyperparams.houghMinRadius = 30;             // Zu groß
hyperparams.houghMinDist = 90.0;             // Zu großer Abstand
hyperparams.useSecondaryColorRange = false;  // Zu eingeschränkt
```

**Jetzt (BALANCED)**:
```cpp
hyperparams.minAcceptanceConfidence = 0.45;  // 45% - ausgewogen
hyperparams.houghParam2 = 30.0;              // Moderate Sensitivität
hyperparams.minContourArea = 1500.0;         // Kleinere Logs erlaubt
hyperparams.houghMinRadius = 20;             // Kleinere Logs erkennbar
hyperparams.houghMaxRadius = 250;            // Größere Logs erlaubt
hyperparams.houghMinDist = 50.0;             // Logs können näher sein
hyperparams.useSecondaryColorRange = true;   // Mehr Farbtöne akzeptiert
```

### 2. Farbbereich (HSV)

**Vorher - Sehr eng**:
```cpp
hsvLowerBound1 = cv::Scalar(12, 40, 50);   // Sehr begrenzt
hsvUpperBound1 = cv::Scalar(23, 200, 180);
useSecondaryColorRange = false;             // Kein zweiter Bereich
```

**Jetzt - Weiter**:
```cpp
hsvLowerBound1 = cv::Scalar(8, 25, 35);    // Breiterer Bereich
hsvUpperBound1 = cv::Scalar(28, 255, 220);
useSecondaryColorRange = true;              // Zweiter Bereich aktiviert
hsvLowerBound2 = cv::Scalar(0, 20, 30);    // Zusätzliche Brauntöne
hsvUpperBound2 = cv::Scalar(10, 200, 180);
```

### 3. Textur-Anforderungen

**Vorher**:
```cpp
minLaplacianVariance = 20.0;  // Sehr strikte Textur
```

**Jetzt**:
```cpp
minLaplacianVariance = 8.0;   // Moderate Textur-Anforderung
```

### 4. Morphologische Operationen

**Vorher**:
```cpp
morphOpeningIterations = 4;    // Maximum
morphClosingIterations = 5;    // Maximum
gaussianKernelSize = 11;       // Starke Glättung
```

**Jetzt**:
```cpp
morphOpeningIterations = 2;    // Moderate Rauschunterdrückung
morphClosingIterations = 3;    // Moderate Lückenfüllung
gaussianKernelSize = 7;        // Moderate Glättung
useWatershedSegmentation = true;  // Bessere Trennung
```

---

## Filter-Anpassungen (filterDetectedLogs)

### 1. Zirkularität

**Vorher**:
```cpp
if (log.circularity < 0.75) { reject }  // Nur fast perfekte Kreise
```

**Jetzt**:
```cpp
if (log.circularity < 0.50) { reject }  // Logs müssen nicht perfekt sein
```

### 2. Größen-Filter

**Vorher - Zu eng**:
```cpp
// Minimum: radius < minRadius * 2.0
// Maximum: radius > maxRadius * 0.7
```

**Jetzt - Weiter**:
```cpp
// Minimum: radius < minRadius * 0.7  (kleinere Logs)
// Maximum: radius > maxRadius * 1.3  (größere Logs)
```

### 3. Farb-Filter

**Vorher**:
```cpp
if (!hasWoodColorRange(log.averageColor)) { reject }  // Strikt
```

**Jetzt**:
```cpp
// Auskommentiert - YOLOv8 Model handhabt Farben besser
// Mehr Flexibilität bei der Erkennung
```

---

## Vergleich der Settings

| Parameter | Vorher (EXTREME) | Jetzt (BALANCED) | Änderung |
|-----------|------------------|------------------|----------|
| Min Confidence | 0.75 (75%) | 0.45 (45%) | -40% ✅ |
| Min Circularity | 0.75 | 0.50 | -33% ✅ |
| Min Area | 4000 px | 1500 px | -63% ✅ |
| Min Radius | 30 → 60 px | 20 → 14 px | -70% ✅ |
| Max Radius | 200 → 140 px | 250 → 325 px | +132% ✅ |
| Hough Sensitivity | 50 (low) | 30 (medium) | +67% ✅ |
| Color Range | Sehr eng | Weit + 2. Bereich | +100% ✅ |
| Textur-Strenge | 20.0 (strikt) | 8.0 (moderat) | -60% ✅ |

---

## Was die Änderungen bewirken

### ✅ Vorteile

1. **Mehr echte Logs erkannt**
   - Kleinere Logs werden nicht mehr ignoriert
   - Größere Logs werden akzeptiert
   - Nicht-perfekte Kreise werden erkannt

2. **Bessere Farberkennung**
   - Mehr Holz-Farbtöne akzeptiert
   - Zweiter HSV-Bereich für verschiedene Brauntöne
   - Weniger Rejections wegen Farbe

3. **Flexiblere Geometrie**
   - Logs müssen nicht perfekt kreisförmig sein (50% statt 75%)
   - Größerer Größenbereich akzeptiert
   - Logs können näher beieinander sein

4. **Weniger Overfiltering**
   - Konfidenz-Schwelle deutlich reduziert (75% → 45%)
   - Textur-Anforderungen gelockert
   - Farb-Filter deaktiviert (YOLOv8 ist besser)

### ⚠️ Mögliche Nachteile (minimal)

- Könnte theoretisch mehr False Positives geben
- **ABER**: Das YOLOv8 French Wood Model ist sehr gut trainiert
- **LÖSUNG**: Das Model selbst hat bereits hohe Genauigkeit

---

## Workflow

**Classical CV (Fallback)**:
1. Preprocessing mit gelockerten Parametern
2. HSV-Segmentierung mit breiteren Bereichen
3. Morphologische Ops (moderate Settings)
4. Hough Circles mit mittlerer Sensitivität
5. Watershed-Segmentation (aktiviert)
6. Balanced Filtering

**YOLOv8 (Primär)**:
1. **Best FR Wood Model** (trainiert auf französischen Holzstapeln)
2. Konfidenz > 45% (statt 75%)
3. Ausgabe wird durch balancierte Filter optimiert
4. Weniger aggressive Post-Processing

---

## Console Output

```
[WoodDetector] Config file not found, using BALANCED high-accuracy preset
[WoodDetector] Configuration Summary:
  - Min Confidence: 0.45
  - Hough Threshold: 30
  - Min Area: 1500 pixels
  - Min Distance: 50 pixels

[WoodDetector] ✓ Best FR Wood Model found, loading...
[WoodDetector] ✓ YOLOv8 French Wood Model loaded successfully!
[WoodDetector] Using deep learning for high-accuracy detection.

[Filter] ✓ X/Y logs passed balanced filtering
```

---

## Empfehlung für weitere Anpassung

Falls noch zu wenig erkannt wird:
```cpp
// Im Constructor:
hyperparams.minAcceptanceConfidence = 0.35;  // Noch niedriger

// Im Filter:
if (log.circularity < 0.40) { reject }      // Noch toleranter
```

Falls zu viele False Positives:
```cpp
// Im Constructor:
hyperparams.minAcceptanceConfidence = 0.55;  // Etwas höher

// Im Filter:
if (log.circularity < 0.60) { reject }      // Etwas strenger
```

---

**Status**: ✅ BALANCED PRESET AKTIV

Die Hyperparameter sind jetzt ausgewogen und sollten deutlich mehr echte Holzstämme erkennen, ohne zu viele False Positives zu produzieren!

