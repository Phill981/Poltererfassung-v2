#!/usr/bin/env python3
"""
Convert YOLOv8 PyTorch model (.pt) to ONNX format for use with OpenCV DNN
"""

import sys
from pathlib import Path

try:
    from ultralytics import YOLO
    print("✓ Ultralytics installed")
except ImportError:
    print("ERROR: ultralytics not installed!")
    print("Install with: pip install ultralytics")
    sys.exit(1)

def convert_to_onnx(pt_path, output_name=None):
    """Convert YOLOv8 .pt model to ONNX format"""
    
    pt_path = Path(pt_path)
    if not pt_path.exists():
        print(f"ERROR: Model file not found: {pt_path}")
        return False
    
    print(f"\n{'='*60}")
    print(f"Converting YOLOv8 Model to ONNX")
    print(f"{'='*60}")
    print(f"Input:  {pt_path}")
    
    # Load the model
    print("\n[1/3] Loading YOLOv8 model...")
    try:
        model = YOLO(str(pt_path))
        print(f"✓ Model loaded successfully")
    except Exception as e:
        print(f"ERROR: Failed to load model: {e}")
        return False
    
    # Determine output path
    if output_name:
        output_path = pt_path.parent / output_name
    else:
        output_path = pt_path.with_suffix('.onnx')
    
    print(f"Output: {output_path}")
    
    # Export to ONNX
    print("\n[2/3] Exporting to ONNX format...")
    try:
        model.export(
            format='onnx',
            imgsz=640,  # Standard input size
            dynamic=True,  # Dynamic batch size
            simplify=True,  # Simplify the ONNX model
            opset=12  # ONNX opset version (compatible with OpenCV)
        )
        print(f"✓ Export successful")
    except Exception as e:
        print(f"ERROR: Export failed: {e}")
        return False
    
    # The export creates a file with the same name but .onnx extension
    # Move/rename if needed
    default_output = pt_path.with_suffix('.onnx')
    if output_name and default_output != output_path:
        import shutil
        shutil.move(str(default_output), str(output_path))
        print(f"✓ Renamed to {output_path.name}")
    
    # Verify the output file
    print("\n[3/3] Verifying ONNX model...")
    if output_path.exists():
        size_mb = output_path.stat().st_size / (1024 * 1024)
        print(f"✓ ONNX model created: {output_path.name} ({size_mb:.2f} MB)")
        print(f"\n{'='*60}")
        print("SUCCESS! Model is ready to use with OpenCV DNN")
        print(f"{'='*60}")
        return True
    else:
        print(f"ERROR: Output file not found: {output_path}")
        return False

if __name__ == "__main__":
    # Convert the specific model
    model_path = "build_new/best_fr_wood_model.pt"
    output_name = "best_fr_wood_model.onnx"
    
    print("\n🔄 YOLOv8 Model Converter")
    print("Converting for use with OpenCV DNN in C++\n")
    
    success = convert_to_onnx(model_path, output_name)
    
    if success:
        print("\n✅ Next steps:")
        print("   1. The model will be automatically loaded by WoodDetector")
        print("   2. Restart the application")
        print("   3. Check the console for 'YOLOv8 model loaded' message")
        sys.exit(0)
    else:
        print("\n❌ Conversion failed")
        sys.exit(1)

