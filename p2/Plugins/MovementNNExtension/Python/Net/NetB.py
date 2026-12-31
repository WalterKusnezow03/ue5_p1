


import torch
import torch.nn as nn

print("import torch done")

from .NetTypes import TransformerNetB as TransformerNetB
from .NetTypes import TransformerNetBLooped as TransformerNetBLooped
from Base.Net.TensorInput import FTensor

from Base.Net import NetBase as NetBase
from Utils.Logger import logger

print("import unet done")



class NetB(NetBase.NetBase):

    def __init__(self):
        print("NNServerMovement_NetB: INIT!")
        super().__init__()        
        print("NNServerMovement_NetB: finish construct!")


    ##override
    def InitializeTensorAndPathNames(self):

        tokenDimenstion = 4 #[x,y,z,t]
        
        #### MUST BE OVERRIDEN IN SUBCLASSES - mirror unreal samples !!! #####
        Tensor = FTensor.FTensor(20,1,tokenDimenstion)
        self.Tensors = [Tensor]

        self.outputTensor = FTensor.FTensor(5,1,tokenDimenstion) ##output tensor

        self.OUT_CHANNELS = 1

        self.checkpointPath = "PyCheckpoint/netBcheckpoint.pth"
        self.ONNXPath = "Python/onnxExport/netB_ONNX.onnx"

        self.logname = "NNServerMovement_NetB"
        #### MUST BE OVERRIDEN IN SUBCLASSES !!! #####

        ##debug
        self.epochs = 500
        self.batch_size = 256 #512 #128 #32 #256

    def OnStartTraining(self):
        print(self.logname, "Start Training")
        self.net.setLooped(False, 0)
        pass
    
    def OnEndTraining(self):
        print(self.logname, "End Training")
        self.net.setLoopedTrue()
        pass

    def SetNumAutoregressLoops(self, numLoops):
        ##set number of auo regress loops if TransformerNetBLooped
        ##is used
        try:
            self.net.setLooped(True, numLoops)
        except AttributeError as error:
            print(self.logname, "Could not set autoregressive loops:", error)
            self.net.setLooped(False, 0)

    def GetNetConfig(self):
        #numAttentionHeads = 4
        #fnnHiddenDim = 16
        #embeddingDim = 16 #128 #64  # Reduced from 128 - 4 input channels don't need 128 dims
        
        
        numAttentionHeads = 8
        fnnHiddenDim = 16
        embeddingDim = 16 #128 #64  # Reduced from 128 - 4 input channels don't need 128 dims
        
        return numAttentionHeads,fnnHiddenDim,embeddingDim


    ##override - called on construct aswell
    def ReInitNet(self):
        Tensor = self.GetInputTensor(0)

        numAttentionHeads, fnnHiddenDim, embeddingDim = self.GetNetConfig()
        
        
        print(self.logname,": Re Init TransformerNetBLooped")
        self.net = TransformerNetBLooped.TransformerNetBLooped(
            numAttentionHeads, 
            embeddingDim, 
            fnnHiddenDim, 
            Tensor, 
            self.outputTensor,
            True,
            5 ##count loops
        )
        print(self.logname,": Re Init TransformerNetBLooped COMPLETE")
        
        
        ##move to gpu if available
        self.net = self.net.to(self.GetDevice())

        self.loss_fn = self.LossFunction

        # Lower learning rate for stability
        self.optimizer = torch.optim.Adam(self.parameters(), lr=1e-3)
 
        if(self.loadCheckpoint()):
            print(self.logname,": loaded model from Storage!")
            super().exportNet()
    
    
    def LossFunction(self, pred, target):
        pred = pred.reshape(pred.shape[0], -1, 4)
        target = target.reshape(target.shape[0], -1, 4)

        # Log predictions vs target
        #logger.log_predictions(pred, target)

        # Split position (x,y,z) and time (t)
        pred_pos = pred[..., :3]
        target_pos = target[..., :3]
        pred_time = pred[..., 3]
        target_time = target[..., 3]
        
        # MSE for position and time separately
        position_loss = torch.nn.functional.mse_loss(pred_pos, target_pos)
        
        # Exponential loss - harshly penalizes large errors
        alpha = 0.1  # Controls harshness (increase for more aggressive penalty)
        #position_loss = torch.mean(torch.exp(alpha * torch.abs(pred_pos - target_pos)) - 1)
        
        time_loss = torch.nn.functional.mse_loss(pred_time, target_time)
        
        # Adjust weights - normalize by scale of data
        # If position values are in 100-1000 range, they naturally have higher loss
        position_weight = 0.9
        time_weight = 0.1
        
        total_loss = position_weight * position_loss + time_weight * time_loss
        
        return total_loss


    def forward(self, x):
        normalized = x
        ##normalized = self.normalizeData(normalized)

        return super().forward(normalized)

    def normalizeData(self, x):
        x = self.normalizeDataAtIndex(x, 0)
        x = self.normalizeDataAtIndex(x, 1)
        x = self.normalizeDataAtIndex(x, 2)
        x = self.normalizeDataAtIndex(x, 3)
        return x


    def normalizeDataAtIndex(self, x, index):
        # x.shape: (batch, seq, 4)
        # Alle Werte des Kanals extrahieren
        channel_data = x[..., index]
        
        # Min/Max berechnen
        min_val = channel_data.min().item()
        max_val = channel_data.max().item()
        
        # Range für Normalisierung
        rangeAll = max_val - min_val
        if rangeAll == 0:
            rangeAll = 1.0

        logger.info(f"TransformerNetB Normalize Index {index}: Range [{min_val:.4f}, {max_val:.4f}] = {rangeAll:.4f}")
        
        # Normalize to [-1, 1]
        x[..., index] = 2 * (channel_data - min_val) / rangeAll - 1
        
        return x
        
        # Normalisieren auf [-1, 1]
        x[..., index] = channel_data  / rangeAll
        return x







