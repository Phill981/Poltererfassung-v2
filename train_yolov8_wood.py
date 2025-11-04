#!/usr/bin/env python3
"""
YOLOv8 Wood Log Detection Training Pipeline
Complete workflow: Dataset → Training → Export → Integration
"""

import os
import sys
import shutil
from pathlib import Path
import cv2
import numpy as np
from typing import List, Tuple
import json
import requests
from tqdm import tqdm
import zipfile

def check_dependencies():
    """Check and install required dependencies"""
    print("=" * 70)
    print("Checking dependencies...")
    print("=" * 70)
    
    required = {
        'ultralytics': 'ultralytics',
        'opencv-python': 'cv2',
        'numpy': 'numpy',
        'pillow': 'PIL',
        'pyyaml': 'yaml',
        'tqdm': 'tqdm',
        'requests': 'requests',
        'onnx': 'onnx',
        'onnxoptimizer': 'onnxoptimizer',
        'onnxsim': 'onnxsim'
        #onnxconverter-common': 'onnxconverter-common',
    }
    
    missing = []
    for package, import_name in required.items():
        try:
            __import__(import_name)
            print(f"✓ {package} installed")
        except ImportError:
            print(f"✗ {package} NOT installed")
            missing.append(package)
    
    if missing:
        print("\nInstalling missing packages...")
        import subprocess
        subprocess.check_call([sys.executable, '-m', 'pip', 'install', '--break-system-packages'] + missing)
        print("✓ All dependencies installed")
    
    return True

def create_dataset_structure(base_dir="wood_dataset"):
    """Create YOLOv8 dataset structure"""
    print("\n" + "=" * 70)
    print("Creating dataset structure...")
    print("=" * 70)
    
    base = Path(base_dir)
    
    # Create directories
    dirs = [
        base / "images" / "train",
        base / "images" / "val",
        base / "images" / "test",
        base / "labels" / "train",
        base / "labels" / "val",
        base / "labels" / "test",
    ]
    
    for dir_path in dirs:
        dir_path.mkdir(parents=True, exist_ok=True)
    
    # Create data.yaml
    yaml_content = f"""# Wood Log Detection Dataset
path: {base.absolute()}  # dataset root dir
train: images/train  # train images
val: images/val  # val images  
test: images/test  # test images

# Classes
names:
  0: wood_log

# Number of classes
nc: 1
"""
    
    with open(base / "data.yaml", "w") as f:
        f.write(yaml_content)
    
    print(f"✓ Dataset structure created at: {base.absolute()}")
    return base

def generate_synthetic_data(output_dir: Path, num_images: int = 500):
    """
    Generate synthetic wood log images for training
    Creates realistic-looking wood pile images with annotations
    """
    print("\n" + "=" * 70)
    print(f"Generating {num_images} synthetic training images...")
    print("=" * 70)
    
    train_dir = output_dir / "images" / "train"
    label_dir = output_dir / "labels" / "train"
    
    for i in tqdm(range(num_images), desc="Generating images"):
        # Create image
        img_size = (1280, 960)  # Higher resolution for better training
        img = np.zeros((img_size[1], img_size[0], 3), dtype=np.uint8)
        
        # Random background (ground/dirt/forest floor)
        bg_color = np.random.randint(40, 100, 3)
        img[:] = bg_color
        
        # Add texture to background
        noise = np.random.randint(-20, 20, img.shape).astype(np.int16)
        img = np.clip(img.astype(np.int16) + noise, 0, 255).astype(np.uint8)
        
        # Add some ground texture
        for _ in range(50):
            x = np.random.randint(0, img_size[0])
            y = np.random.randint(0, img_size[1])
            size = np.random.randint(3, 15)
            color = np.random.randint(30, 90, 3)
            cv2.circle(img, (x, y), size, color.tolist(), -1)
        
        # Generate random logs
        num_logs = np.random.randint(5, 25)  # Varied number of logs
        labels = []
        
        for j in range(num_logs):
            # Random position (avoid edges)
            cx = np.random.randint(80, img_size[0] - 80)
            cy = np.random.randint(80, img_size[1] - 80)
            
            # Random size (varied)
            radius = np.random.randint(20, 100)
            
            # Wood color (brown tones - more variety)
            h = np.random.randint(8, 28)  # Brown hue
            s = np.random.randint(60, 180)
            v = np.random.randint(80, 200)
            wood_color = cv2.cvtColor(
                np.uint8([[[h, s, v]]]), 
                cv2.COLOR_HSV2BGR
            )[0][0]
            
            # Draw main log circle
            cv2.circle(img, (cx, cy), radius, wood_color.tolist(), -1)
            
            # Add wood rings (tree growth rings)
            num_rings = np.random.randint(3, 8)
            for ring in range(num_rings):
                ring_radius = int(radius * (ring / num_rings))
                if ring_radius > 2:
                    ring_color = np.clip(
                        wood_color.astype(np.int16) + np.random.randint(-25, 25, 3),
                        0, 255
                    ).astype(np.uint8)
                    cv2.circle(img, (cx, cy), ring_radius, ring_color.tolist(), 2)
            
            # Add center point (pith)
            center_offset_x = np.random.randint(-5, 5)
            center_offset_y = np.random.randint(-5, 5)
            cv2.circle(img, (cx + center_offset_x, cy + center_offset_y), 
                      3, (int(wood_color[0] * 0.7), int(wood_color[1] * 0.7), int(wood_color[2] * 0.7)), -1)
            
            # Add some cracks/imperfections
            for _ in range(np.random.randint(0, 3)):
                angle = np.random.uniform(0, 2 * np.pi)
                length = radius // 2
                x1 = int(cx + np.cos(angle) * length * 0.3)
                y1 = int(cy + np.sin(angle) * length * 0.3)
                x2 = int(cx + np.cos(angle) * length)
                y2 = int(cy + np.sin(angle) * length)
                crack_color = np.clip(wood_color.astype(np.int16) - 30, 0, 255).astype(np.uint8)
                cv2.line(img, (x1, y1), (x2, y2), crack_color.tolist(), 1)
            
            # Add some bark texture
            if np.random.random() > 0.3:  # 70% have visible bark
                bark_points = []
                for angle in np.linspace(0, 2 * np.pi, 20):
                    r_offset = np.random.randint(-3, 3)
                    px = int(cx + np.cos(angle) * (radius + r_offset))
                    py = int(cy + np.sin(angle) * (radius + r_offset))
                    bark_points.append((px, py))
                
                bark_color = np.clip(wood_color.astype(np.int16) - np.random.randint(20, 40, 3), 0, 255).astype(np.uint8)
                for k in range(len(bark_points)):
                    p1 = bark_points[k]
                    p2 = bark_points[(k + 1) % len(bark_points)]
                    cv2.line(img, p1, p2, bark_color.tolist(), 2)
            
            # YOLO format: class x_center y_center width height (normalized)
            x_norm = cx / img_size[0]
            y_norm = cy / img_size[1]
            w_norm = (radius * 2) / img_size[0]
            h_norm = (radius * 2) / img_size[1]
            
            # Only add if within bounds
            if 0 < x_norm < 1 and 0 < y_norm < 1:
                labels.append(f"0 {x_norm:.6f} {y_norm:.6f} {w_norm:.6f} {h_norm:.6f}")
        
        # Add some lighting variations
        if np.random.random() > 0.5:
            # Add brightness variation
            alpha = np.random.uniform(0.7, 1.3)
            beta = np.random.randint(-20, 20)
            img = cv2.convertScaleAbs(img, alpha=alpha, beta=beta)
        
        # Save image
        img_file = train_dir / f"synth_{i:05d}.jpg"
        cv2.imwrite(str(img_file), img)
        
        # Save labels
        if labels:
            label_file = label_dir / f"synth_{i:05d}.txt"
            with open(label_file, 'w') as f:
                f.write('\n'.join(labels))
    
    print(f"✓ Generated {num_images} synthetic images")
    return num_images

def create_validation_set(output_dir: Path, num_images: int = 100):
    """Create validation dataset"""
    print("\n" + "=" * 70)
    print(f"Generating {num_images} validation images...")
    print("=" * 70)
    
    val_img_dir = output_dir / "images" / "val"
    val_label_dir = output_dir / "labels" / "val"
    
    # Similar to training but with different random seed
    np.random.seed(42)
    
    for i in tqdm(range(num_images), desc="Generating validation"):
        img_size = (1280, 960)
        img = np.zeros((img_size[1], img_size[0], 3), dtype=np.uint8)
        
        bg_color = np.random.randint(40, 100, 3)
        img[:] = bg_color
        noise = np.random.randint(-20, 20, img.shape).astype(np.int16)
        img = np.clip(img.astype(np.int16) + noise, 0, 255).astype(np.uint8)
        
        num_logs = np.random.randint(3, 15)
        labels = []
        
        for j in range(num_logs):
            cx = np.random.randint(80, img_size[0] - 80)
            cy = np.random.randint(80, img_size[1] - 80)
            radius = np.random.randint(25, 90)
            
            h = np.random.randint(10, 25)
            s = np.random.randint(70, 160)
            v = np.random.randint(90, 190)
            wood_color = cv2.cvtColor(np.uint8([[[h, s, v]]]), cv2.COLOR_HSV2BGR)[0][0]
            
            cv2.circle(img, (cx, cy), radius, wood_color.tolist(), -1)
            
            for ring in range(np.random.randint(2, 6)):
                ring_radius = int(radius * (ring / 6))
                if ring_radius > 2:
                    ring_color = np.clip(wood_color.astype(np.int16) + np.random.randint(-20, 20, 3), 0, 255).astype(np.uint8)
                    cv2.circle(img, (cx, cy), ring_radius, ring_color.tolist(), 2)
            
            x_norm = cx / img_size[0]
            y_norm = cy / img_size[1]
            w_norm = (radius * 2) / img_size[0]
            h_norm = (radius * 2) / img_size[1]
            
            if 0 < x_norm < 1 and 0 < y_norm < 1:
                labels.append(f"0 {x_norm:.6f} {y_norm:.6f} {w_norm:.6f} {h_norm:.6f}")
        
        img_file = val_img_dir / f"val_{i:05d}.jpg"
        cv2.imwrite(str(img_file), img)
        
        if labels:
            label_file = val_label_dir / f"val_{i:05d}.txt"
            with open(label_file, 'w') as f:
                f.write('\n'.join(labels))
    
    # Reset random seed
    np.random.seed(None)
    
    print(f"✓ Generated {num_images} validation images")
    return num_images

def train_yolov8(data_yaml: str, epochs: int = 100, img_size: int = 640, batch: int = 16):
    """
    Train YOLOv8 model on wood log dataset
    """
    try:
        from ultralytics import YOLO
    except ImportError:
        print("Error: ultralytics not installed")
        print("Installing ultralytics...")
        import subprocess
        subprocess.check_call([sys.executable, '-m', 'pip', 'install', 'ultralytics', '--break-system-packages'])
        from ultralytics import YOLO
    
    print("\n" + "=" * 70)
    print("Training YOLOv8 Wood Log Detection Model")
    print("=" * 70)
    print(f"Configuration:")
    print(f"  - Model: YOLOv8n (nano - fastest)")
    print(f"  - Epochs: {epochs}")
    print(f"  - Image size: {img_size}")
    print(f"  - Batch size: {batch}")
    print(f"  - Data: {data_yaml}")
    print("=" * 70)
    
    # Load a pretrained YOLOv8n model
    model = YOLO('yolov8n.pt')
    
    # Train the model
    results = model.train(
        data=data_yaml,
        epochs=epochs,
        imgsz=img_size,
        batch=batch,
        name='wood_log_detector',
        project='runs/detect',
        device='cpu',  # Change to 'cuda' or '0' if GPU available
        patience=20,
        save=True,
        plots=True,
        val=True,
        pretrained=True,
        optimizer='Adam',
        lr0=0.01,
        lrf=0.01,
        momentum=0.937,
        weight_decay=0.0005,
        warmup_epochs=3,
        warmup_momentum=0.8,
        box=7.5,
        cls=0.5,
        dfl=1.5,
        hsv_h=0.015,
        hsv_s=0.7,
        hsv_v=0.4,
        degrees=0.0,
        translate=0.1,
        scale=0.5,
        shear=0.0,
        perspective=0.0,
        flipud=0.0,
        fliplr=0.5,
        mosaic=1.0,
        mixup=0.0,
    )
    
    print("\n" + "=" * 70)
    print("✓ Training complete!")
    print("=" * 70)
    print(f"Best model: runs/detect/wood_log_detector/weights/best.pt")
    print(f"Last model: runs/detect/wood_log_detector/weights/last.pt")
    
    return model, results

def export_to_onnx(model_path: str, output_path: str = None):
    """
    Export trained model to ONNX format for C++ integration
    """
    try:
        from ultralytics import YOLO
    except ImportError:
        print("Error: ultralytics not installed")
        return None
    
    print("\n" + "=" * 70)
    print("Exporting Model to ONNX")
    print("=" * 70)
    
    model = YOLO(model_path)
    
    # Export to ONNX
    onnx_path = model.export(
        format='onnx',
        dynamic=True,
        simplify=True,
        opset=12,
    )
    
    print(f"\n✓ Model exported to: {onnx_path}")
    print("\nTo use in C++ application:")
    print("1. Copy the .onnx file to: build_new/wood_yolov8.onnx")
    print("2. The application will automatically use it")
    
    return onnx_path

def main():
    import argparse
    parser = argparse.ArgumentParser(description="YOLOv8 Wood Log Detection Training")
    parser.add_argument('--setup', action='store_true', help='Setup dataset structure')
    parser.add_argument('--generate', type=int, metavar='N', help='Generate N synthetic images')
    parser.add_argument('--train', action='store_true', help='Train YOLOv8 model')
    parser.add_argument('--epochs', type=int, default=100, help='Number of epochs')
    parser.add_argument('--batch', type=int, default=16, help='Batch size')
    parser.add_argument('--export', type=str, metavar='MODEL', help='Export model to ONNX')
    parser.add_argument('--full', action='store_true', help='Run full pipeline (setup + generate + train + export)')
    
    args = parser.parse_args()
    
    print("\n" + "=" * 70)
    print("YOLOv8 Wood Log Detection Training Pipeline")
    print("=" * 70)
    
    # Check dependencies
    check_dependencies()
    
    if args.full:
        # Full pipeline
        print("\n🚀 Running FULL PIPELINE...")
        
        # 1. Setup
        dataset_dir = create_dataset_structure("wood_dataset")
        
        
        # 2. Generate data
        generate_synthetic_data(dataset_dir, num_images=500)
        create_validation_set(dataset_dir, num_images=100)
        
        # 3. Train
        data_yaml = str(dataset_dir / "data.yaml")
        model, results = train_yolov8(data_yaml, epochs=args.epochs, batch=args.batch)
        
        # 4. Export
        best_model = "runs/detect/wood_log_detector/weights/best.pt"
        if os.path.exists(best_model):
            onnx_path = export_to_onnx(best_model)
            
            # Copy to build directory
            build_dir = Path("build_new")
            if build_dir.exists():
                shutil.copy(onnx_path, build_dir / "wood_yolov8.onnx")
                print(f"\n✓ Model copied to: {build_dir / 'wood_yolov8.onnx'}")
        
        print("\n" + "=" * 70)
        print("✓ FULL PIPELINE COMPLETE!")
        print("=" * 70)
        print("\nYour YOLOv8 model is ready to use!")
        print("Restart the application to use the new model.")
        
    elif args.setup:
        create_dataset_structure()
    
    elif args.generate:
        dataset_dir = Path("wood_dataset")
        if not dataset_dir.exists():
            dataset_dir = create_dataset_structure()
        generate_synthetic_data(dataset_dir, args.generate)
        create_validation_set(dataset_dir, args.generate // 5)
    
    elif args.train:
        data_yaml = "wood_dataset/data.yaml"
        if not os.path.exists(data_yaml):
            print("Error: Dataset not found. Run with --setup and --generate first")
            sys.exit(1)
        train_yolov8(data_yaml, epochs=args.epochs, batch=args.batch)
    
    elif args.export:
        if not os.path.exists(args.export):
            print(f"Error: Model file not found: {args.export}")
            sys.exit(1)
        export_to_onnx(args.export)
    
    else:
        print("\nUsage examples:")
        print("  Full pipeline:  python train_yolov8_wood.py --full")
        print("  Setup only:     python train_yolov8_wood.py --setup")
        print("  Generate data:  python train_yolov8_wood.py --generate 500")
        print("  Train model:    python train_yolov8_wood.py --train --epochs 100")
        print("  Export model:   python train_yolov8_wood.py --export runs/detect/wood_log_detector/weights/best.pt")

if __name__ == "__main__":
    main()
