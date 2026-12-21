import torch

from .TransformerNetB import TransformerNetB

##### not tested #####
class TransformerNetBLooped(TransformerNetB):

    def __init__(
        self, 
        num_heads, 
        embeddingDimension, 
        ffn_hidden_dim, 
        inTensor, 
        outTensor,
        loopTrue,
        loopCount
    ):
        print("TransformerNetBLooped init")
        super().__init__(num_heads, embeddingDimension, ffn_hidden_dim, inTensor, outTensor)
        self.setLooped(loopTrue, loopCount)

    

    def setLooped(self, flag, count):
        if count > 0:
            self.Loop = flag
            self.loopCount = max(abs(count), 1)
            return
        else:
            self.Loop = False

    def setLoopedTrue(self):
        self.setLooped(True, self.loopCount)
       

    def CheckInput(self, x, count):
        if not isinstance(count, int) or isinstance(count, bool) or count < 1:
            print("TransformerNetBLooped count must be a positive integer")
            return False
        
        if not self.InShape(x):
            print("TransformerNetBLooped Input shape does not match the configured input tensor")
            return False
        
        if (
            self.InTensor.H != 1
            or self.OutTensor.H != 1
            or self.InTensor.Channels != self.OutTensor.Channels
            or not 0 < self.OutTensor.W <= self.InTensor.W
        ):
            print("TransformerNetBLooped Input and output must be compatible token sequences")
            return False
        return True

    def LoopForward(self, x: torch.Tensor, count: int) -> torch.Tensor:
        print("TransformerNetBLooped loop ", count)

        ##debug
        #return super().forward(x)
        
        if self.CheckInput(x, count) == False:
            print("TransformerNetBLooped cannot do loop forward")
            return None

        input_shape = x.shape
        tokens = x.reshape(x.shape[0], self.InTensor.W, self.InTensor.Channels)
        predictions = []

        i = 0
        for _ in range(count):
            prediction = super().forward(tokens.reshape(input_shape))
            
            print("TransformerNetBLooped looped ", i , " ", len(predictions))
            i += 1

            next_tokens = prediction.reshape(x.shape[0], self.OutTensor.W, self.OutTensor.Channels)
            ##append to out data
            predictions.append(next_tokens)
            tokens = torch.cat((tokens[:, self.OutTensor.W:, :], next_tokens), dim=1)

        print("TransformerNetBLooped looped ", len(predictions))
        return torch.cat(predictions, dim=1)

    ##override
    def forward(self, x: torch.Tensor) -> torch.Tensor:
        if self.Loop == True:
            #print("TransformerNetBLooped forward LOOP")
            count = max(self.loopCount, 5)
            return self.LoopForward(x, count)
        else:
            #print("TransformerNetBLooped forward DEFAULT")
            return super().forward(x)
            