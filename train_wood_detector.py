#!/usr/bin/env python3
"""
Wood Detection Model Training Script
Optional deep learning enhancement for wood detection

This script provides utilities to:
1. Download and prepare training datasets
2. Train YOLOv8 or custom models for wood log detection
3. Export models for integration with the C++ application

Requirements:
    pip install ultralytics opencv-python pillow numpy torch torchvision
"""

import os
import sys
import argparse
from pathlib import Path
import cv2
import numpy as np
from typing import List, Tuple

def download_sample_dataset():
    """
    Download sample wood log dataset for training
    
    Note: Replace with actual dataset download logic
    For production, consider datasets from:
    - Custom labeled wood log images
    - Forestry databases
    - Synthetic data generation
    """
    print("=" * 60)
    print("Wood Log Dataset Preparation")
    print("=" * 60)
    
    print("\nFor training a custom wood detection model, you need:")
    print("1. Images of wood logs (min 100-500 images)")
    print("2. Annotations in YOLO format (bounding boxes)")
    print("3. Organized directory structure:")
    print("   dataset/")
    print("     ├── images/")
    print("     │   ├── train/")
    print("     │   └── val/")
    print("     ├── labels/")
    print("     │   ├── train/")
    print("     │   └── val/")
    print("     └── data.yaml")
    
    print("\n" + "=" * 60)
    print("Sample Dataset Sources:")
    print("=" * 60)
    print("1. Roboflow: https://universe.roboflow.com/")
    print("2. Custom collection with LabelImg or CVAT")
    print("3. Synthetic data generation")
    
    return None

def create_dataset_structure(output_dir: str = "dataset"):
    """
    Create standard YOLO dataset structure
    """
    base = Path(output_dir)
    
    # Create directories
    dirs = [
        base / "images" / "train",
        base / "images" / "val",
        base / "images" / "test",
        base / "labels" / "train",
        base / "labels" / "val",
        base / "labels" / "test"
    ]
    
    for dir_path in dirs:
        dir_path.mkdir(parents=True, exist_ok=True)
    
    # Create data.yaml
    yaml_content = """# Wood Log Detection Dataset
train: ../dataset/images/train
val: ../dataset/images/val
test: ../dataset/images/test

# Classes
nc: 1  # number of classes
names: ['wood_log']  # class names
"""
    
    with open(base / "data.yaml", "w") as f:
        f.write(yaml_content)
    
    print(f"✓ Created dataset structure at: {base.absolute()}")
    print("\nNext steps:")
    print("1. Add images to images/train and images/val")
    print("2. Add corresponding labels to labels/train and labels/val")
    print("3. Run training: python train_wood_detector.py --train")
    
    return base

def augment_images(image_dir: str, output_dir: str):
    """
    Apply data augmentation to increase dataset size
    """
    print("\nAugmenting images...")
    
    image_files = list(Path(image_dir).glob("*.jpg")) + list(Path(image_dir).glob("*.png"))
    output_path = Path(output_dir)
    output_path.mkdir(parents=True, exist_ok=True)
    
    augmentations = [
        ("flip_h", lambda img: cv2.flip(img, 1)),
        ("flip_v", lambda img: cv2.flip(img, 0)),
        ("bright", lambda img: cv2.convertScaleAbs(img, alpha=1.2, beta=20)),
        ("dark", lambda img: cv2.convertScaleAbs(img, alpha=0.8, beta=-20)),
        ("blur", lambda img: cv2.GaussianBlur(img, (5, 5), 0)),
    ]
    
    for img_file in image_files:
        img = cv2.imread(str(img_file))
        if img is None:
            continue
        
        # Save original
        cv2.imwrite(str(output_path / img_file.name), img)
        
        # Apply augmentations
        for aug_name, aug_func in augmentations:
            aug_img = aug_func(img)
            new_name = f"{img_file.stem}_{aug_name}{img_file.suffix}"
            cv2.imwrite(str(output_path / new_name), aug_img)
    
    print(f"✓ Augmented {len(image_files)} images to {output_path}")

def train_yolov8(data_yaml: str, epochs: int = 100, img_size: int = 640):
    """
    Train YOLOv8 model for wood log detection
    """
    try:
        from ultralytics import YOLO
    except ImportError:
        print("Error: ultralytics package not found")
        print("Install with: pip install ultralytics")
        return None
    
    print("\n" + "=" * 60)
    print("Training YOLOv8 Wood Detection Model")
    print("=" * 60)
    
    # Load a pretrained model
    model = YOLO('yolov8n.pt')  # nano model (fastest)
    # Alternatives: yolov8s.pt, yolov8m.pt, yolov8l.pt, yolov8x.pt
    
    # Train the model
    results = model.train(
        data=data_yaml,
        epochs=epochs,
        imgsz=img_size,
        batch=16,
        name='wood_detector',
        project='runs/detect',
        device='cpu',  # Change to 'cuda' if GPU available
        patience=20,   # Early stopping
        save=True,
        plots=True,
        val=True,
    )
    
    print("\n✓ Training complete!")
    print(f"Best model saved at: runs/detect/wood_detector/weights/best.pt")
    
    return model

def export_model(model_path: str, output_format: str = "onnx"):
    """
    Export trained model to ONNX format for C++ integration
    """
    try:
        from ultralytics import YOLO
    except ImportError:
        print("Error: ultralytics package not found")
        return None
    
    print("\n" + "=" * 60)
    print(f"Exporting model to {output_format.upper()}")
    print("=" * 60)
    
    model = YOLO(model_path)
    
    # Export to ONNX (compatible with OpenCV DNN)
    if output_format == "onnx":
        model.export(format='onnx', dynamic=True, simplify=True)
        print(f"\n✓ Model exported to: {model_path.replace('.pt', '.onnx')}")
        print("\nTo use in C++ application:")
        print("1. Copy the .onnx file to your models directory")
        print("2. Update DetectionHyperparameters:")
        print("   params.useDeepLearning = true;")
        print("   params.modelPath = 'path/to/model.onnx';")
        print("   params.modelType = 'yolov8';")
    
    return model_path.replace('.pt', '.onnx')

def evaluate_model(model_path: str, test_images: str):
    """
    Evaluate model on test images
    """
    try:
        from ultralytics import YOLO
    except ImportError:
        print("Error: ultralytics package not found")
        return None
    
    print("\n" + "=" * 60)
    print("Evaluating Model")
    print("=" * 60)
    
    model = YOLO(model_path)
    
    # Run inference on test images
    test_path = Path(test_images)
    image_files = list(test_path.glob("*.jpg")) + list(test_path.glob("*.png"))
    
    results = model.predict(
        source=test_images,
        save=True,
        project='runs/detect',
        name='evaluation',
        conf=0.25,
        iou=0.45,
    )
    
    print(f"\n✓ Evaluated {len(image_files)} images")
    print(f"Results saved to: runs/detect/evaluation/")
    
    return results

def generate_synthetic_data(num_images: int = 100, output_dir: str = "synthetic"):
    """
    Generate synthetic wood log images for training
    Useful when real data is limited
    """
    print("\n" + "=" * 60)
    print(f"Generating {num_images} Synthetic Images")
    print("=" * 60)
    
    output_path = Path(output_dir)
    output_path.mkdir(parents=True, exist_ok=True)
    
    for i in range(num_images):
        # Create synthetic wood log image
        img = np.zeros((640, 640, 3), dtype=np.uint8)
        
        # Random background (ground/dirt)
        bg_color = np.random.randint(60, 120, 3)
        img[:] = bg_color
        
        # Add noise
        noise = np.random.randint(-20, 20, img.shape).astype(np.int16)
        img = np.clip(img.astype(np.int16) + noise, 0, 255).astype(np.uint8)
        
        # Generate random logs
        num_logs = np.random.randint(3, 8)
        labels = []
        
        for j in range(num_logs):
            # Random position and size
            cx = np.random.randint(100, 540)
            cy = np.random.randint(100, 540)
            radius = np.random.randint(30, 80)
            
            # Wood color (brown tones)
            wood_h = np.random.randint(10, 30)
            wood_s = np.random.randint(80, 200)
            wood_v = np.random.randint(60, 180)
            wood_color = cv2.cvtColor(
                np.uint8([[[wood_h, wood_s, wood_v]]]), 
                cv2.COLOR_HSV2BGR
            )[0][0]
            
            # Draw log
            cv2.circle(img, (cx, cy), radius, 
                      wood_color.tolist(), -1)
            
            # Add texture (rings)
            for r in range(10, radius, 10):
                ring_color = np.clip(
                    wood_color.astype(np.int16) + np.random.randint(-15, 15), 
                    0, 255
                ).astype(np.uint8)
                cv2.circle(img, (cx, cy), r, 
                          ring_color.tolist(), 1)
            
            # YOLO format: class x_center y_center width height (normalized)
            x_norm = cx / 640.0
            y_norm = cy / 640.0
            w_norm = (radius * 2) / 640.0
            h_norm = (radius * 2) / 640.0
            labels.append(f"0 {x_norm:.6f} {y_norm:.6f} {w_norm:.6f} {h_norm:.6f}")
        
        # Save image
        img_file = output_path / f"synthetic_{i:04d}.jpg"
        cv2.imwrite(str(img_file), img)
        
        # Save label
        label_file = output_path / f"synthetic_{i:04d}.txt"
        with open(label_file, 'w') as f:
            f.write('\n'.join(labels))
    
    print(f"✓ Generated {num_images} synthetic images at: {output_path.absolute()}")

def main():
    parser = argparse.ArgumentParser(
        description="Wood Detection Model Training Utility"
    )
    
    parser.add_argument(
        '--setup', 
        action='store_true',
        help='Create dataset directory structure'
    )
    
    parser.add_argument(
        '--synthetic',
        type=int,
        metavar='NUM',
        help='Generate NUM synthetic training images'
    )
    
    parser.add_argument(
        '--augment',
        type=str,
        metavar='DIR',
        help='Augment images in directory DIR'
    )
    
    parser.add_argument(
        '--train',
        action='store_true',
        help='Train YOLOv8 model'
    )
    
    parser.add_argument(
        '--data',
        type=str,
        default='dataset/data.yaml',
        help='Path to data.yaml file'
    )
    
    parser.add_argument(
        '--epochs',
        type=int,
        default=100,
        help='Number of training epochs'
    )
    
    parser.add_argument(
        '--export',
        type=str,
        metavar='MODEL',
        help='Export model at MODEL path to ONNX'
    )
    
    parser.add_argument(
        '--evaluate',
        type=str,
        metavar='MODEL',
        help='Evaluate MODEL on test images'
    )
    
    parser.add_argument(
        '--test-dir',
        type=str,
        default='dataset/images/test',
        help='Test images directory'
    )
    
    args = parser.parse_args()
    
    print("\n" + "=" * 60)
    print("Wood Detection Model Training Utility")
    print("=" * 60)
    
    if args.setup:
        create_dataset_structure()
    
    elif args.synthetic:
        generate_synthetic_data(args.synthetic)
    
    elif args.augment:
        augment_images(args.augment, args.augment + "_augmented")
    
    elif args.train:
        if not os.path.exists(args.data):
            print(f"Error: Data file not found: {args.data}")
            print("Run with --setup first to create dataset structure")
            sys.exit(1)
        train_yolov8(args.data, args.epochs)
    
    elif args.export:
        if not os.path.exists(args.export):
            print(f"Error: Model file not found: {args.export}")
            sys.exit(1)
        export_model(args.export)
    
    elif args.evaluate:
        if not os.path.exists(args.evaluate):
            print(f"Error: Model file not found: {args.evaluate}")
            sys.exit(1)
        evaluate_model(args.evaluate, args.test_dir)
    
    else:
        download_sample_dataset()
        print("\nUsage examples:")
        print("  Setup dataset:      python train_wood_detector.py --setup")
        print("  Generate data:      python train_wood_detector.py --synthetic 100")
        print("  Augment images:     python train_wood_detector.py --augment dataset/images/train")
        print("  Train model:        python train_wood_detector.py --train")
        print("  Export to ONNX:     python train_wood_detector.py --export runs/detect/wood_detector/weights/best.pt")
        print("  Evaluate:           python train_wood_detector.py --evaluate runs/detect/wood_detector/weights/best.pt")
        print("\n" + "=" * 60)

if __name__ == "__main__":
    main()

