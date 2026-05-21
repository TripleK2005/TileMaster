import torch
from train import TileMasterNet, export_onnx
import os

def test_export():
    device = torch.device('cpu')
    model = TileMasterNet().to(device)
    export_path = os.path.normpath(
        os.path.join(os.path.dirname(__file__), "..", "build", "assets", "bot_model.onnx"))
    os.makedirs(os.path.dirname(export_path), exist_ok=True)
    export_onnx(model, export_path)
    print("Export done")

if __name__ == '__main__':
    test_export()
