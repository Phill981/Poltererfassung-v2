# Wood Vision App - Design Documentation

## Overview

Wood Vision App is a professional desktop tool for analyzing and counting wood logs using computer vision. The application features a modern, clean interface with a dark theme and intuitive navigation.

## Design Philosophy

- **Clean & Modern**: Dark-focused UI with a professional look
- **Easy to Use**: Intuitive sidebar navigation and clear workflow
- **Consistent**: Helvetica Neue font throughout, rounded corners (8px radius)
- **Focused**: Green-yellow accent color (#B8D92E) guides user attention
- **Professional**: Polished UI elements and smooth user experience

## Application Structure

### Main Window Layout

The app uses a two-column layout:

```
┌─────────────────────────────────────────┐
│  Sidebar  │  Main Content Area          │
│  (220px)  │  (Stacked Widget Pages)     │
│           │                             │
│  Logo     │                             │
│           │                             │
│  📊 Dashboard │  Selected Page Content  │
│  📷 Scan      │                         │
│  📋 History   │                         │
│           │                             │
│  ⚙ Settings  │                         │
└─────────────────────────────────────────┘
```

### Sidebar Navigation

**Fixed Width**: 220px
**Background**: Dark surface color (#252525)
**Components**:
- Logo at top (80x80px)
- Navigation buttons (Dashboard, Scan, History)
- Settings button at bottom

**Button States**:
- Default: Transparent background
- Hover: Light accent tint
- Active: Full accent color (#B8D92E) with dark text

## Pages & Features

### 1. Loading Screen

**Purpose**: Displayed during app initialization
**Components**:
- Centered logo (128x128px)
- "Loading Wood Vision App..." text
- Simple spinner/progress indicator
**Duration**: 1.5 seconds

### 2. Activation Screen

**Purpose**: License key entry for first-time users
**Components**:
- Centered logo (100x100px)
- Title: "Activate Wood Vision App"
- Instructions text
- License key input field
- "Activate" button (accent color)
- Error message display

**Validation**: 
- Demo mode: Accepts any key with 4+ characters
- Production: Would validate against server

### 3. Dashboard

**Purpose**: Overview of scanning activity and quick access to recent scans

**Layout**:
- Title: "Dashboard"
- Stats section with 5 cards in 2x3 grid:
  - Scans Today
  - Last 7 Days
  - Total Logs
  - Total Volume (m³)
  - Average Accuracy (%)
- Recent Scans list (clickable)

**Stat Cards**:
- Size: Flexible grid
- Min Height: 120px
- Content: Icon emoji, large value, small label
- Background: Surface color
- Border: Subtle (#444)
- Radius: 12px

### 4. Scan Workflow (Multi-Step)

A guided, step-by-step process for analyzing wood logs:

#### Step 1: Choose Pictures
- Title: "Step 1: Choose Pictures"
- Instructions for optimal photo overlap (30%+)
- Photo list with thumbnails
- Buttons:
  - "Add Photos"
  - "Remove Selected"
  - "Next: Analyze →" (accent color, enabled when 1+ photos)

#### Step 2: Analyze Images
- Title: "Step 2: Analyzing Images"
- Status label showing current operation:
  - "Step 1/2: Stitching images together..."
  - "Step 2/2: Detecting wood logs..."
- Indeterminate progress bar
- Info text about processing time

**Processing**:
1. Single image: Load directly
2. Multiple images: Stitch using ImageStitcher
3. Detect wood using WoodDetector
4. Handle errors gracefully with clear messages

#### Step 3: Review Results
- Title: "Step 3: Review Results"
- Split layout:
  - Left (2/3): Processed image with detected logs highlighted
  - Right (1/3): Summary panel
    - Total Logs (large number)
    - Estimated Volume (m³)
    - Confidence percentage
- Action buttons:
  - "Edit Results" (optional step)
  - "New Scan" (start over)
  - "Save Scan" (accent color, prominent)

#### Step 4: Edit Results (Optional)
- Title: "Step 4: Edit Results (Optional)"
- Instructions for manual editing
- Interactive image editor:
  - Click and drag to add log outlines
  - Right-click to remove outlines
- Buttons:
  - "Cancel"
  - "Save Changes" (accent color)

### 5. History

**Purpose**: View and manage all past scans

**List View**:
- Title: "Scan History"
- Search box (filters by text)
- Filter dropdown:
  - All Scans
  - Today
  - Last 7 Days
  - Last 30 Days
- Scan list items showing:
  - Date & time
  - Log count
  - Volume

**Detail View**:
- Back button: "← Back to History"
- Large image display
- Details row with:
  - Date & Time
  - Log Count
  - Volume
  - Accuracy
- Action buttons:
  - "Export Report"
  - "Delete Scan" (red accent)

### 6. Settings

**Purpose**: App configuration and information

**Sections**:

#### Appearance
- Theme: Dark / Light
- Text Size: Standard / Large

#### License Information
- License Key (masked display)
- Valid Until date
- "Change License Key" button

#### About
- App version display
- Copyright notice
- "Contact Support" button with contact info

## Theme System

### Dark Theme (Default)

```
Background:      #1A1A1A
Surface:         #252525
Accent:          #B8D92E (green-yellow)
Text Primary:    #FFFFFF
Text Secondary:  #888888
Border:          #444444
```

### Light Theme

```
Background:      #FFFFFF
Surface:         #F5F5F5
Accent:          #B8D92E
Text Primary:    #000000
Text Secondary:  #666666
Border:          #CCCCCC
```

### Typography

**Font Family**: Helvetica Neue (fallback: Helvetica, Arial, sans-serif)

**Sizes**:
- Title: 28pt, Bold
- Section Header: 18pt, Bold
- Large Value: 32pt, Bold
- Button: 14pt, Bold
- Body: 13pt, Regular
- Small: 12pt, Regular

### Component Styles

#### Buttons
- Border Radius: 8px
- Padding: 10px 20px
- Min Height: 40px (standard), 50px (primary)
- Primary: Accent color background, dark text
- Hover: Lighter accent (#C8E940)
- Pressed: Darker accent (#A0C020)
- Disabled: Gray (#555555)

#### Input Fields
- Border: 2px solid #444
- Border Radius: 8px
- Padding: 8px
- Focus: Accent color border

#### Cards/Frames
- Background: Surface color
- Border: 1px solid #444
- Border Radius: 12px
- Padding: 15-20px

#### Lists
- Item Padding: 10px
- Item Radius: 6px
- Hover: Light accent tint
- Selected: Accent tint (20% opacity)

## Data Flow

### Scan Workflow
1. User selects photos → `ChoosePicturesWidget`
2. Photos sent to analysis → `AnalyzeWidget`
3. `ImageStitcher` combines images (if multiple)
4. `WoodDetector` analyzes for logs
5. Results displayed → `ReviewResultsWidget`
6. Optional manual editing → `EditResultsWidget`
7. Save to file system with timestamp
8. Add to `HistoryWidget`

### Data Storage

**Scans**:
- Location: `~/Pictures/WoodVisionApp/scans/`
- Format: `scan_YYYYMMDD_HHMMSS.jpg`
- Metadata: Stored in QSettings or separate JSON

**Settings**:
- Location: System settings (QSettings)
- Organization: "WoodVision"
- Application: "WoodVisionApp"
- Keys:
  - `license/key`
  - `license/activated`
  - `license/activationDate`
  - `appearance/theme`
  - `appearance/textSize`

## Technical Implementation

### Widgets

**Page Widgets**:
- `LoadingWidget`: Initial loading screen
- `ActivationWidget`: License activation
- `DashboardWidget`: Statistics and recent scans
- `ScanWidget`: Multi-step scan workflow container
  - `ChoosePicturesWidget`
  - `AnalyzeWidget`
  - `ReviewResultsWidget`
  - `EditResultsWidget`
- `HistoryWidget`: Scan history with detail view
- `SettingsWidget`: App settings and info

**Main Window**:
- `MainWindow`: Container with sidebar and stacked widget
- Navigation management
- Theme application
- Startup sequence

### Dependencies

- **Qt 5**: UI framework
  - Core, Gui, Widgets modules
- **OpenCV**: Image processing
  - Image stitching
  - Wood detection
- **C++17**: Modern C++ features

## User Experience Guidelines

### Navigation
- Sidebar always visible and accessible
- Active page clearly indicated
- Smooth transitions between pages

### Feedback
- Loading states with progress indicators
- Clear error messages with actionable advice
- Success confirmations after important actions
- Status updates during long operations

### Consistency
- Same button sizes and colors throughout
- Consistent spacing (20-30px between sections)
- Uniform border radius (8px for buttons, 12px for cards)
- Helvetica Neue font everywhere

### Accessibility
- High contrast ratios (especially in dark theme)
- Clear hover states
- Large touch targets (min 40px height)
- Readable font sizes

## Future Enhancements

Potential features for future versions:

1. **Export Formats**: PDF reports, CSV data export
2. **Cloud Sync**: Backup scans to cloud storage
3. **Advanced Editing**: More sophisticated manual correction tools
4. **Batch Processing**: Process multiple scan sessions at once
5. **Analytics Dashboard**: Trends over time, comparative analysis
6. **Team Features**: Multi-user support, shared scans
7. **API Integration**: Connect with inventory management systems
8. **Mobile Companion**: iOS/Android app for on-site scanning
9. **Custom Reports**: Customizable report templates
10. **Print Support**: Direct printing of scan results

## Building & Running

See `README.md` and `QUICKSTART.md` for build instructions.

### Quick Start
```bash
cd build
cmake ..
make
./WoodVisionApp
```

## License Activation

For testing, any license key with 4+ characters will activate the app in demo mode.

Production deployment would integrate with a license server for validation.

