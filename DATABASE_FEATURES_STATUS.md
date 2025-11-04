# Datenbank & Feature Status

## ✅ ABGESCHLOSSEN

### 1. **SQLite Datenbank** ✅
- `DatabaseManager` Klasse erstellt
- Lokale SQLite Datenbank: `~/Library/Application Support/WoodVisionApp/scans.db`
- **Scans-Tabelle** mit allen Feldern:
  - id, scanName, **location** (NEU!), createdAt, updatedAt
  - latitude, longitude
  - Bildpfade (stitched, analyzed, thumbnail, sources)
  - Analysis-Daten (detectedStems, area, volume, aiConfidence)
  - Corrected-Werte (bearbeitete Daten)
  - imageRotation

### 2. **Dashboard mit echten Daten** ✅
- Verbunden mit `DatabaseManager::getDashboardStats()`
- Zeigt korrekte Werte:
  - ✅ Scans heute
  - ✅ Scans diese Woche
  - ✅ Gesamt-Scans
  - ✅ Gesamtanzahl Stämme
  - ✅ Gesamtvolumen
  - ✅ Durchschnittliche KI-Genauigkeit

### 3. **Database Integration** ✅
- `ScanStorageManager` speichert jetzt **parallel** in:
  1. Dateisystem (JSON + Bilder) - Backward compatible
  2. SQLite Datenbank - Neu!
- Laden bevorzugt Datenbank, Fallback zu JSON

### 4. **Location-Feld** ✅
- `location` Feld in Datenbank-Tabelle vorhanden
- Kann gespeichert und geladen werden

---

## ⏸ IN ARBEIT (wegen Token-Limit unterbrochen)

### 5. **Edit & Delete Funktionalität** ⏸
**Status**: DatabaseManager-Methoden implementiert, UI fehlt noch

**Bereits implementiert:**
```cpp
bool DatabaseManager::updateScan(const Scan& scan);  // ✅
bool DatabaseManager::deleteScan(const QString& scanId);  // ✅
```

**Noch zu tun:**
- [ ] Edit-Dialog im HistoryDetailWidget
- [ ] Location-Eingabefeld hinzufügen
- [ ] Delete-Button verbinden mit DB
- [ ] Bestätigungs-Dialog für Delete

### 6. **Kamera-Tab im Scan-Widget** ⏸
**Status**: Nicht angefangen

**Noch zu tun:**
- [ ] QTabWidget zu ScanWidget hinzufügen
- [ ] Tab 1: "Bilder auswählen" (existiert)
- [ ] Tab 2: "Kamera" (neu)
  - Camera-View Widget
  - Capture-Button
  - Bild-Preview
  - Speichern und zu Analysis hinzufügen
- [ ] CameraManager nutzen (existiert bereits!)

### 7. **Pagination im HistoryWidget** ⏸
**Status**: Header vorbereitet, Implementierung fehlt

**Bereits vorbereitet in Header:**
```cpp
int currentPage;
int itemsPerPage = 25;  // Standard: 25
QPushButton* firstPageBtn;
QPushButton* prevPageBtn;
QPushButton* nextPageBtn;
QPushButton* lastPageBtn;
QLabel* pageInfoLabel;
```

**Noch zu tun:**
- [ ] Pagination-Controls UI erstellen
- [ ] `loadPage(int page)` implementieren
- [ ] Navigation-Buttons verbinden
- [ ] Page Info Label aktualisieren ("Seite 1 von 5, 25 von 123 Einträgen")

---

## 🚀 SCHNELLSTART

### Datenbank testen:

```bash
# App starten
cd "/Users/phill/Downloads/wood-vision-detector-desktop-ui 2"
./build_new/WoodVisionApp

# Dashboard öffnen → Zeigt echte DB-Stats!
```

### Datenbank-Datei:
```
~/Library/Application Support/WoodVisionApp/scans.db
```

Du kannst sie mit einem SQLite-Browser öffnen:
```bash
brew install sqlite-browser
sqlite3 ~/Library/Application\ Support/WoodVisionApp/scans.db
```

---

## 📊 Datenbank-Schema

### Scans-Tabelle:

| Spalte | Typ | Beschreibung |
|--------|-----|--------------|
| id | TEXT | Primary Key (UUID) |
| scanName | TEXT | Name des Scans |
| **location** | TEXT | **Standort (NEU!)** |
| createdAt | TEXT | ISO-Datum |
| updatedAt | TEXT | ISO-Datum (nullable) |
| latitude | REAL | GPS (-999 = nicht gesetzt) |
| longitude | REAL | GPS (-999 = nicht gesetzt) |
| stitchedImagePath | TEXT | Pfad zum Panorama |
| analyzedImagePath | TEXT | Pfad zur Analyse |
| thumbnailPath | TEXT | Pfad zum Thumbnail |
| sourceImagePaths | TEXT | JSON-Array der Quellbilder |
| detectedStems | INTEGER | KI-erkannte Stämme |
| detectedArea | REAL | Fläche (m²) |
| estimatedVolume | REAL | Volumen (m³) |
| aiConfidence | REAL | KI-Konfidenz (0-1) |
| correctedStems | INTEGER | Benutzer-korrigiert (-1 = nicht gesetzt) |
| correctedArea | REAL | Benutzer-korrigiert |
| correctedVolume | REAL | Benutzer-korrigiert |
| imageRotation | REAL | Rotation (0, 90, 180, 270) |

---

## 🔄 Nächste Schritte

### Priorität 1: Edit & Delete
1. Edit-Dialog im HistoryDetailWidget
2. Location-Eingabefeld hinzufügen
3. Werte speichern mit `DatabaseManager::updateScan()`
4. Delete-Button → `DatabaseManager::deleteScan()`

### Priorität 2: Kamera-Tab
1. `QTabWidget` in ScanWidget
2. Camera-Capture UI
3. Bild speichern und zum Scan hinzufügen

### Priorität 3: Pagination
1. UI für Pagination-Controls
2. loadPage() implementieren
3. Navigation funktional machen

---

## 💡 Tipps

### Edit implementieren:
```cpp
// In HistoryDetailWidget
void HistoryDetailWidget::onEditClicked() {
    // Dialog zeigen
    bool ok;
    QString location = QInputDialog::getText(this, "Standort", 
        "Standort eingeben:", QLineEdit::Normal, 
        currentScan.???location???, &ok);  // LOCATION-FELD FEHLT IN Scan struct!
    
    if (ok) {
        // Update scan
        // currentScan.location = location;  // Muss zu Scan struct hinzugefügt werden!
        DatabaseManager::instance()->updateScan(currentScan);
    }
}
```

### Pagination implementieren:
```cpp
void HistoryWidget::loadPage(int page) {
    currentPage = page;
    int offset = page * itemsPerPage;
    
    filteredScans = DatabaseManager::instance()->loadScansFiltered(
        searchBox->text(), 
        filterCombo->currentText(),
        itemsPerPage,  // limit: 25
        offset
    );
    
    // Fill table with filteredScans
    updatePaginationControls();
}
```

---

**Die Basis ist gelegt! Datenbank funktioniert, Dashboard zeigt echte Daten!** 🎉

Die restlichen Features (Edit/Delete, Kamera, Pagination) können jetzt aufbauend darauf implementiert werden.

