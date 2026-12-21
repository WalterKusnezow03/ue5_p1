
### message buffer which is unpacted into different types of shared memory commands

class MessageBuffer:




    def __init__(self):
        super().__init__()

    def setupVariables(self):
        self.prefix = "none"
        self.hasMessage = False
        self.MemoryPageShortTag = "none"
        self.tagname = "none" 
        self.size = 0 
        self.shortTag = "none"

        self.ExtractedMemoryPageNoMutex = False
        self.ExtractedMemoryPageWithMutex = False

    def prefixIsShutDown(self):
        return self.prefix == "SHUTDOWN"

    def prefixIsFrameId(self):
        return self.prefix == "FRAMEID"

    def prefixIsFrameIdClose(self):
        return self.prefix == "FRAMEIDCLOSE"

    def HasMessage(self):
        return self.hasMessage

    ## get for shared memory
    def IfGetShortTag(self):
        flag = False
        if self.MemoryPageShortTag != "none":
            flag = True
        return flag, self.MemoryPageShortTag

    def IfGetSharedMemoryDataNoMutex(self):
        flag = (
              self.ExtractedMemoryPageNoMutex and 
              len(self.tagname) >= 2 and 
               self.size > 0
        )
        return flag, self.tagname, self.size, self.shortTag
    
    def IfGetSharedMemoryDataWithMutex(self):
        return self.ExtractedMemoryPageWithMutex, self.tagname, self.size, self.semMutexName, self.shortTag

    ##### internal methods #####
    def _ExtractMemoryPageShortTag(self, message):
        if len(message) >= 4:
            self.MemoryPageShortTag = message[3]

    def _ExtractMemoryPageNoMutex(self, message):
        if len(message) == 4:
            self.tagname, self.size, self.shortTag = message[1], int(message[2]), message[3]
            self.ExtractedMemoryPageNoMutex = True

    def _ExtractMemoryPageWithMutex(self, message):
        if(len(message) == 5):
            self.tagname, self.size, self.semMutexName, self.shortTag = message[1], int(message[2]), message[3], message[4]
            self.ExtractedMemoryPageWithMutex = True

    def SetupFromMessageArray(self, message):
        print(self.logName, "NNServer Setup MessageBuffer From Buffer", len(message))
        self.setupVariables()
        if len(message) > 0:
            self.prefix = message[0]
            self.hasMessage = True
        
            self._ExtractMemoryPageShortTag(message)
            self._ExtractMemoryPageNoMutex(message)
            self._ExtractMemoryPageWithMutex(message)
            
            

        pass