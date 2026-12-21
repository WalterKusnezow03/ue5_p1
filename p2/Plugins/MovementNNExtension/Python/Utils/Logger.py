import logging
import os
from datetime import datetime

class NNLogger:
    """Logger for NN training with file output"""
    
    _instance = None
    
    def __new__(cls):
        if cls._instance is None:
            cls._instance = super().__new__(cls)
            cls._instance._initialized = False
        return cls._instance
    
    def __init__(self):
        if self._initialized:
            return
        
        self._initialized = True
        
        # Create Logs directory relative to this script
        script_dir = os.path.dirname(os.path.abspath(__file__))
        log_dir = os.path.join(script_dir, "Logs")
        os.makedirs(log_dir, exist_ok=True)
        
        # Create logger
        self.logger = logging.getLogger("NNMovement")
        self.logger.setLevel(logging.DEBUG)
        
        # Timestamp for log file
        timestamp = datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
        log_file = os.path.join(log_dir, f"netB_training_{timestamp}.log")
        
        # File handler
        file_handler = logging.FileHandler(log_file)
        file_handler.setLevel(logging.DEBUG)
        
        # Console handler (optional, can be silent)
        console_handler = logging.StreamHandler()
        console_handler.setLevel(logging.INFO)
        
        # Formatter
        formatter = logging.Formatter(
            '%(asctime)s - %(name)s - %(levelname)s - %(message)s',
            datefmt='%Y-%m-%d %H:%M:%S'
        )
        file_handler.setFormatter(formatter)
        console_handler.setFormatter(formatter)
        
        # Add handlers
        self.logger.addHandler(file_handler)
        self.logger.addHandler(console_handler)
    
    def debug(self, msg):
        self.logger.debug(msg)
    
    def info(self, msg):
        self.logger.info(msg)
    
    def warning(self, msg):
        self.logger.warning(msg)
    
    def error(self, msg):
        self.logger.error(msg)
    
    def log_predictions(self, pred, target, step=None):
        """Log prediction vs ground truth statistics"""
        import torch
        
        # Convert to numpy if needed
        if isinstance(pred, torch.Tensor):
            pred = pred.detach().cpu().numpy()
        if isinstance(target, torch.Tensor):
            target = target.detach().cpu().numpy()
        
        # Compute statistics
        import numpy as np
        mae = np.abs(pred - target).mean()
        mse = np.square(pred - target).mean()
        rmse = np.sqrt(mse)
        
        # Relative error (avoid division by zero)
        target_magnitude = np.abs(target).mean() + 1e-6
        rel_error = mae / target_magnitude
        
        step_str = f"Step {step}: " if step is not None else ""
        self.logger.info(
            f"{step_str}Pred Stats - Shape: {pred.shape}, "
            f"Min: {pred.min():.4f}, Max: {pred.max():.4f}, Mean: {pred.mean():.4f}"
        )
        self.logger.info(
            f"{step_str}Target Stats - Shape: {target.shape}, "
            f"Min: {target.min():.4f}, Max: {target.max():.4f}, Mean: {target.mean():.4f}"
        )
        self.logger.info(
            f"{step_str}Error Metrics - MAE: {mae:.4f}, RMSE: {rmse:.4f}, "
            f"Rel.Error: {rel_error:.4f}"
        )

# Singleton instance
logger = NNLogger().logger
