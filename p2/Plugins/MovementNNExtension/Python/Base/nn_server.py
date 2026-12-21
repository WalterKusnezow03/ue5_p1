# nn_server.py
print("NNServer NN_SERVER MODULE START")
import socket, struct

from .InputOutput import receiver
from .SharedMemory.sharedMemory import UnrealSharedFrame
from .SharedMemory.sharedMemoryMap import UnrealSharedMemoryMap
from . import ArgExtract
from .NNServerMessage.MessageBuffer import MessageBuffer as MessageBuffer
##from NNBase import CNNBase

print("NNServer NN_SERVER MODULE LOADED")

########## always send empty messages if nothing happens: otherwise TCP will be blocking! ##########
########## Fixing attempts not sucessfull yet, is a workaround! ##########

### import globally into other plugins ###
class NNServer:
    def __init__(self):
        self.openedconnection = True
        ##self.sharedMemoryObj = None

        self.sharedMemoryMap = UnrealSharedMemoryMap()

        ##self.s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        ## -- setup socket --
        ##self.s.bind(("127.0.0.1", 5050))
        ##self.s.listen(1)
        ##print("NNServer Python server ready") ###printed in unreal pipe ANNSocket::Python: Python server ready
        ##self.connection, self.addr = self.s.accept()
        ##print("NNServer Connection from", self.addr)

        ##CNNBase.debugTorch()
        self.SHUTDOWNFLAG = False

        self.PORT = 5050

        self.setupLogName()


        ##setup connection
        self.setupConnection()

        self.setupFrameNames()
        self.setupFlags()

    ## OVERRIDE ##
    def setupLogName(self):
        self.logName = "NNServer"

    def findPortFromArgs(self):
        port = ArgExtract.ArgumentExtractor.GetArgAsInt("PORT_")
        if port != None:
            print(self.logName, "NNServer Extracted Port(", port, ")")
            self.PORT = port
        else:
            print(self.logName, "NNServer Extracted Port None")

    def setupConnection(self):
        self.findPortFromArgs()
        self.s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.s.bind(("127.0.0.1", self.PORT))
        self.s.listen(1)
        print(self.logName, "NNServer Python server ready")
        print(self.logName, "NNServer Waiting for connection...")
        self.connection, self.addr = self.s.accept()
        print(self.logName, "NNServer Connection from", self.addr, " port ", self.PORT)

    ## OVERRIDE ##
    def setupFrameNames(self):
        ##same as cpp socket (ANNPathFinderSocket)
        self.frameNameRequest = "ANNPathFinderSFIN"
        self.frameNameResult = "ANNPathFinderSFRES"
        self.frameNameGroundThruth = "ANNPathFinderSFGT"
        self.frameNameNNType = "ANNPathFinderSFNN"
        self.frameNameBatch = "ANNPathFinderSFB"

    def setupFlags(self):
        self.bWaitingForGroundTruth = False
        self.resultData = None
        self.bWaitingForBatch = True
        self.doBatchTraining = True
        self.trainLive = False

    def ShutDownTriggered(self):
        return self.SHUTDOWNFLAG == True
        
        
    def Tick(self):
        if(self.openedconnection):
            self.ReceiveSocketMessage()
            ##print("NNServer receive finish")
            self.ProcessSharedMemory()
            ##print("NNServer receive finish process shared mem")

    def ReceiveSocketMessage(self):
        data = receiver.receive(self.connection)
        if data:
            ##print("NNServer received data")
            ##message = receiver.unpackMessageToString(data)
            message = receiver.unpackMessageToStringSplit(data, "_") #unpackMessageToString(data)
            ##print("NNServer received data as string: ", message)

            ##mirror
            print(self.logName, "mirror: ", data)

            self.ProcessMessage(message)

    

    def OnShutDown(self):
        print(self.logName, "NNServer OnShutDown Save net")
        self.SaveNet()
        print(self.logName, "NNServer OnShutDown FINISHED")
        print("PYTHON_SAFE_TO_EXIT")
        return

    def ProcessMessage(self, message):
        if self.anySelfPage(message) == False:
            print(self.logName, "debug NNServer Try findFrameName Failed", message)
        else:
            print(self.logName, "debug NNServer Try findFrameName Ok", message)

        ##process deprecated
        if(len(message) > 0):
            prefix = message[0]
            print(self.logName, "NNServer process message", prefix, " ", message)
            if(prefix == "SHUTDOWN"):
                self.OnShutDown()
                self.closeConnect()
                self.SHUTDOWNFLAG = True

            if(prefix == "FRAMEID" or prefix == "FRAMEIDCLOSE"):
                print(self.logName, "NNServer received data as string: FRAME ID DATA: ", message)
                self.CloseAndReopenSharedMemoryCommand(message)

        ##process
        """buffer = MessageBuffer()
        buffer.SetupFromMessageArray(message)
        if buffer.HasMessage():
            print(self.logName, "NNServer Has message")
            if buffer.prefixIsShutDown():
                self.OnShutDown()
                self.closeConnect()
                self.SHUTDOWNFLAG = True
            if buffer.prefixIsFrameId() or buffer.prefixIsFrameIdClose():
                print(self.logName, "NNServer received data as string: FRAME ID DATA: ", message)
                self.CloseAndReopenSharedMemoryCommand(buffer, message)
        else:
            print(self.logName, "NNServer Has message FALSE")"""

    def closeConnect(self):

        try:
            self.connection.shutdown(socket.SHUT_RDWR)
        except:
            pass

        try:
            self.connection.close()
        except:
            pass

        try:
            self.s.close()
        except:
            pass

        ##self.connection.close()
        ##self.s.close()
        self.openedconnection = False
        print(self.logName, "SHUTDOWN_CONFIRMED")

    def GetSelfPages(self):
        arrayThis = [
            self.frameNameRequest,
            self.frameNameResult,
            self.frameNameGroundThruth,
            self.frameNameNNType,
            self.frameNameBatch,
        ]
        return arrayThis
        


    def anySelfPage(self, messageArray):
        arrayThis = self.GetSelfPages()
        print(self.logName, "NNServer Try findPageName", arrayThis, " in ", messageArray)
        for word in messageArray:
            for name in arrayThis:
                if name in word or name == word:
                    return True


        return False

    
    #def CloseAndReopenSharedMemoryCommand(self, bufferMessage, message):
    def CloseAndReopenSharedMemoryCommand(self, message):
        ##check if the memory page is assigned to this py script. ##
        if self.anySelfPage(message) == False:
            
            #print(self.logName, "NNServer Try findBatchName Failed" message)
            return

        """print(self.logName, " NNServer Process Message buffer", message)
        if bufferMessage.HasMessage():
            if bufferMessage.prefixIsFrameId():
                flag, shortTag = bufferMessage.IfGetShortTag()
                if flag:
                    self.UpdateIfNewBatchReceived(shortTag)

                flag, tagname, size, shortTag = bufferMessage.IfGetSharedMemoryDataNoMutex()
                if flag:
                    if(self.sharedMemoryMap):
                        self.sharedMemoryMap.CloseAndReopenPage(tagname, size, shortTag)
                        print(self.logName, "NNServer FRAME ID: REOPEN SHARED MEMORY ", tagname, " ", size)

                flag, tagname, size, semMutexName, shortTag = bufferMessage.IfGetSharedMemoryDataWithMutex()
                if flag:
                    if(self.sharedMemoryMap):
                        self.sharedMemoryMap.CloseAndReopenPageSemaphore(tagname, size, semMutexName, shortTag)
                        print(self.logName, "NNServer FRAME ID: REOPEN SHARED MEMORY ", tagname, " ", size, " ", semMutexName)
        """


        #### deprecated ####
        if(len(message) >= 2):
            prefix = message[0]
            if(prefix == "FRAMEID"):  

                print(self.logName, "NNServer FRAME ID: MESSAGE", message)
                if(len(message) >= 4):
                    shortTag = message[3]
                    self.UpdateIfNewBatchReceived(shortTag)

                self.ProcessMessageAs4Part(message)
                self.ProcessMessageAs5Part(message)

            if(prefix == "FRAMEIDCLOSE"):
                #closePage(self, shortTag):
                ##print("NNServer FRAME ID: CLOSE SHARED MEMORY ", tagname)
                return

    def ProcessMessageAs4Part(self, message):
        if(len(message) == 4):
            tagname, size, shortTag = message[1], int(message[2]), message[3]
            if(len(tagname) < 2):
                return
            if(int(size) < 1):
                return
            if(self.sharedMemoryMap):
                self.sharedMemoryMap.CloseAndReopenPage(tagname, size, shortTag)
                print(self.logName, "NNServer FRAME ID: REOPEN SHARED MEMORY ", tagname, " ", size)
        pass

    def ProcessMessageAs5Part(self, message):
        if(len(message) == 5):
            tagname, size, semMutexName, shortTag = message[1], int(message[2]), message[3], message[4]
            if(len(tagname) < 2):
                return
            if(int(size) < 1):
                return
            if(self.sharedMemoryMap):
                self.sharedMemoryMap.CloseAndReopenPageSemaphore(tagname, size, semMutexName, shortTag)
                print(self.logName, "NNServer FRAME ID: REOPEN SHARED MEMORY ", tagname, " ", size, " ", semMutexName)
        pass

    def TagIsGroundTruthButDontTrainLive(self, tag):
        return tag == self.frameNameGroundThruth and (self.trainLive == False)           

    def UpdateIfNewBatchReceived(self, someTag):
        print(self.logName, "CHECK NEW BATCH ", someTag)
        if someTag == self.frameNameBatch:
            print(self.logName, "CHECK NEW BATCH OK ", someTag, " == ", self.frameNameBatch)
            self.bWaitingForBatch = True      

    

    def ProcessSharedMemory(self):
        ##self.sharedMemoryMap.ShowMap() ##debug
        #self.ProcessSharedMemorySwitchNNType()
        self.ProcessBatchOnce()
        self.WriteResultDataIfPending()
        
        if(self.bWaitingForGroundTruth):
            self.ProcessSharedMemoryByTag(self.frameNameGroundThruth)
            return
    

        self.ProcessSharedMemoryByTag(self.frameNameRequest)
        
        
        return
        
        ##old
        #print("NNServer receive -> ProcessSharedMemory")
        #if(self.sharedMemoryMap):
            ##read
        #    return 
        #else:
        #    print("NNServer NO memory Object! ")


    def ProcessSharedMemoryByTag(self, shortTag):
        if(self.sharedMemoryMap):
            page = self.sharedMemoryMap.findPage(shortTag)
            if(page != None):
                ##if data ready: read, flag read / false
                    ##process data, wait for result.
                
                ##isReady()
                ##writeReadyFalse()
                if(page.isReady()):
                    
                    

                    ## default process data
                    data = page.read_data_only_float_array()                    
                    ##print("NNServerPathfinder shared mem Page Data Len of (",shortTag, "): ", len(data))
                    page.writeReadyFalse()
                    self.ProcessDataByMemoryTag(data, shortTag)
            #else:
                #print(self.logName, "NNServer shared mem Page not found", shortTag)

    ##process data as float buffer
    def ProcessDataByMemoryTag(self, data, shortTag):
        print(self.logName, "NNServer Data Process, Len of (",shortTag, "): ", len(data))

        if(shortTag == self.frameNameRequest):
            if(self.bWaitingForGroundTruth):
                print(self.logName, "NNServer_RUN_NN_RETURNED: WAIT GT")
                return
            print(self.logName, "NNServer_RUN_NN")
            ##run net
            NetRef = self.GetNet()
            if(NetRef != None):
                self.resultData = NetRef.forwardBinData(data)
                ##self.resultData = self.Net.forwardBinData(data)
                self.bWaitingForGroundTruth = True
                self.bResultDataWritten = False

                ##write result
                print(self.logName,"NNServer_RUN_NN_Finish_A", len(self.resultData))
                ##self.WriteResultDataIfPending()

            return

        ##process frame data ground truth -> if life training enabled: do
        if(shortTag == self.frameNameGroundThruth):
            if(self.bWaitingForGroundTruth):

                self.bWaitingForGroundTruth = False ##ready for a new request

                NetRef = self.GetNet()
                if(NetRef != None):
                    NetRef.showLoss(data)


                if(self.trainLive):
                    print(self.logName, "NNServer_RUN_NN_BACKPROP ", len(data))

                    if(NetRef != None):
                        NetRef.Net.learnData(data)
                    

                    ##self.Net.learnData(data)
                    print(self.logName,"NNServer_RUN_NN_BACKPROP_FINISH", len(data))
                return

    def WriteResultDataIfPending(self):
        if(self.resultData != None and self.bResultDataWritten == False):
            print(self.logName,"NNServer_RequestFinishAvailable Start")
            resultPage = self.sharedMemoryMap.findPage(self.frameNameResult)
            if(resultPage != None):
                resultPage.write_data_only_float_array(self.resultData)
                resultPage.writeReadyTrue()
                print(self.logName,"NNServer_RequestFinishAvailable Write! float:", len(self.resultData), " uint8 ", len(self.resultData) * 4)
                self.resultData = None
                self.bResultDataWritten = True ##mark as true
                return
            else:
                print(self.logName,"NNServer_RequestFinishAvailable BUT RESULT PAGE NOT SETUP")
            
        return

    def GetNet(self):
        #if(self.netSwitcher != None):
        #    return self.netSwitcher.GetActiveNet()
        return None

    def SaveNet(self):
        if(self.netSwitcher != None):
            self.netSwitcher.SaveAll()

    def ProcessBatchOnce(self):
    
        if self.bWaitingForBatch:
            print(self.logName,"NNServer_ProcessBatch_Waiting find Page ", self.frameNameBatch)
            if(self.sharedMemoryMap):
                page = self.sharedMemoryMap.findPage(self.frameNameBatch)
                if(page != None):
                    print(self.logName,"NNServer_ProcessBatch_Waiting found Page ", self.frameNameBatch)
                    if(page.isReady()):
                        print(self.logName,"NNServer_ProcessBatch")
                        print(self.logName,"NNServer_ProcessBatch")
                        data = page.read_data_only_float_array()
                        ##print("NNServerPathfinder shared mem Page Data Len of (",shortTag, "): ", len(data))
                        page.writeReadyFalse()

                        ##block - testing needed
                        if self.doBatchTraining == False:
                            self.bWaitingForBatch = False
                            return
                    
                        ##feed
                        ##self.Net.TrainFromBatchBinary(data)
                        NetRef = self.GetNet()
                        if(NetRef != None):
                            NetRef.TrainFromBatchBinary(data)

                        self.bWaitingForBatch = False
        return

    def closeConnect(self):
        try:
            if self.connection:
                self.connection.close()
                print(self.logName,"NNServer Connection closed")
        except Exception as e:
            print(f"NNServer Error closing connection: {e}")
        
        try:
            if self.s:
                self.s.close()
                print("NNServer Socket closed")
        except Exception as e:
            print(f"NNServer Error closing socket: {e}")

    ##### DESTRUKTOR
    def __del__(self):
        try:
            if self.connection:
                self.connection.close()
        except:
            pass

        try:
            if self.s:
                self.s.close()
        except:
            pass

        print(self.logName,"NNServer sockets closed on delete")






#######  RUNNER ########

def Run():
    ## run until process finished
    serverVar = NNServer()
    print("NNServerBase Server RUN")
    while True and (serverVar.SHUTDOWNFLAG != True):
        serverVar.Tick()
    print("NNServerBase Server EXIT")
    serverVar.closeConnect()

##Run()











