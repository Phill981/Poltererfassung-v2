# Wood Vision App - Quick Start Guide

## First Time Launch

### 1. Start the Application
```bash
cd wood-vision-detector-desktop-ui
./start.sh
```

or if already built:
```bash
cd build
./WoodVisionApp
```

### 2. Loading Screen
- You'll see the Wood Vision logo
- App loads for ~1.5 seconds
- Automatic transition to next screen

### 3. License Activation
- **First time only**: Enter license key
- For testing: Type any 4+ characters (e.g., "test1234")
- Click **Activate**
- Activation is remembered for future launches

### 4. Welcome to Dashboard!
You're now in the main app with the sidebar navigation.

## Main Interface

```
┌──────────────────────────────────────────────┐
│  SIDEBAR    │    MAIN CONTENT AREA           │
│             │                                 │
│  [Logo]     │                                 │
│             │                                 │
│  📊 Dashboard │   [Current Page Content]    │
│  📷 Scan      │                              │
│  📋 History   │                              │
│             │                                 │
│  ⚙ Settings  │                              │
└──────────────────────────────────────────────┘
```

## Quick Actions

### View Statistics (Dashboard)
1. Click **Dashboard** in sidebar (already selected by default)
2. See today's scans, weekly totals, log counts, volume, and accuracy
3. View recent scans list at bottom
4. Double-click any recent scan to view details

### Start a New Scan
1. Click **Scan** in sidebar
2. **Step 1 - Choose Pictures**:
   - Click "Add Photos"
   - Select 1 or more images of log piles
   - Click "Next: Analyze →"

3. **Step 2 - Analyzing**:
   - Wait while images are stitched and analyzed
   - Progress bar shows status
   - Usually takes 5-30 seconds

4. **Step 3 - Review Results**:
   - View processed image with detected logs
   - Check summary panel (right side):
     - Total log count
     - Estimated volume
     - Confidence percentage
   - Click "Save Scan" to save to history
   - Or "Edit Results" for manual adjustments
   - Or "New Scan" to start over

### Edit Results (Optional)
1. From Step 3, click "Edit Results"
2. **Step 4 - Edit**:
   - Click and drag on image to add log outlines
   - Right-click on outlines to remove them
   - Click "Save Changes" when done
   - Or "Cancel" to go back

### View Past Scans
1. Click **History** in sidebar
2. Use search box to find specific scans
3. Use filter dropdown to filter by date:
   - All Scans
   - Today
   - Last 7 Days
   - Last 30 Days
4. Double-click any scan to view details
5. From detail view:
   - Export report
   - Delete scan
   - Click "← Back to History" to return

### Adjust Settings
1. Click **Settings** (gear icon) at bottom of sidebar
2. **Appearance**:
   - Theme: Dark (default) or Light
   - Text Size: Standard or Large
3. **License Information**:
   - View current license key
   - Check expiration date
   - Click "Change License Key" to update
4. **About**:
   - View app version
   - See copyright info
   - Click "Contact Support" for help

## Keyboard Shortcuts

Currently, navigation is primarily mouse-driven. Keyboard shortcuts may be added in future versions.

## Tips for Best Results

### Taking Photos
- Ensure good lighting
- Take photos from consistent distance
- For multiple photos: overlap by at least 30%
- Hold camera steady (avoid motion blur)
- Capture entire log pile in frame

### Image Selection
- Use high-resolution images (min 1920x1080)
- Avoid heavily compressed images
- Clear, unobstructed view of logs
- Consistent lighting across all images

### Scanning Workflow
- One scan = one log pile
- Start new scan for each different pile
- Save scans regularly to build history
- Use descriptive filenames when exporting

## Common Tasks

### Export a Scan
1. Go to History
2. Open scan detail view
3. Click "Export Report"
4. Choose location and format

### Delete Old Scans
1. Go to History
2. Open scan detail view
3. Click "Delete Scan" (red button)
4. Confirm deletion

### Switch Themes
1. Go to Settings
2. Under Appearance, change "Theme" dropdown
3. Select "Light" or "Dark"
4. Theme applies immediately

### Check License Status
1. Go to Settings
2. View "License Information" section
3. See current key and expiration
4. Contact support if expired

## Data Locations

### Saved Scans
```
~/Pictures/WoodVisionApp/scans/
```
Format: `scan_YYYYMMDD_HHMMSS.jpg`

### Settings
Stored in system settings:
- macOS: `~/Library/Preferences/com.WoodVision.WoodVisionApp.plist`
- Linux: `~/.config/WoodVision/WoodVisionApp.conf`
- Windows: Registry under `HKEY_CURRENT_USER\Software\WoodVision\WoodVisionApp`

## Troubleshooting Quick Fixes

### App won't start
```bash
# Rebuild the app
cd build
make clean
cmake .. && make
./WoodVisionApp
```

### License activation fails
- Ensure you entered at least 4 characters
- For demo mode: any text works
- Check internet connection (production mode)

### Analysis fails
- Check that images are valid (not corrupted)
- Ensure images show wood logs clearly
- Try with fewer images first (1-2)
- Check console output for error details

### Images won't load
- Verify file format (PNG, JPG, JPEG, BMP supported)
- Check file permissions
- Ensure images aren't too large (max ~20MB each)

### Settings not saving
- Check write permissions in settings directory
- Try running as administrator (Windows) or check permissions (Linux/macOS)

## Command Line

### Build from scratch
```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### Run with debug output
```bash
cd build
./WoodVisionApp 2>&1 | tee app.log
```

### Clean build
```bash
rm -rf build
mkdir build && cd build
cmake .. && make
```

## Getting Help

### In-App Support
Settings → About → Contact Support

### Documentation
- **README.md**: Full documentation
- **APP_DESIGN.md**: Design specifications
- **This file**: Quick reference

### Support Channels
- Email: support@woodvision.com
- Phone: +1 (555) 123-4567
- Web: www.woodvision.com

## Feature Overview

| Feature | Location | What it does |
|---------|----------|--------------|
| Dashboard | Sidebar → 📊 | View statistics and recent scans |
| New Scan | Sidebar → 📷 | Create new log pile analysis |
| History | Sidebar → 📋 | Browse and manage past scans |
| Settings | Sidebar → ⚙ | Customize app and manage license |
| Theme | Settings → Appearance | Switch between Dark/Light |
| Export | History → Detail → Export | Save scan as report |
| Edit | Scan → Step 3 → Edit | Manual correction of detections |

## Next Steps

After initial setup:
1. **Try a test scan** with sample images
2. **Explore the dashboard** to see statistics
3. **Review history** to see saved scans
4. **Adjust settings** to your preference
5. **Start real scanning** with your log pile photos

## Updates & Changelog

Check README.md for:
- Latest version information
- New features
- Bug fixes
- Known issues

## Production Tips

For production use:
- Use valid license key from vendor
- Back up scan data regularly
- Monitor disk space for saved scans
- Keep app updated to latest version
- Review exported reports for accuracy

---

**Need more help?** See the full README.md or APP_DESIGN.md for detailed information.

**Ready to scan?** Click **Scan** in the sidebar and get started! 🚀
