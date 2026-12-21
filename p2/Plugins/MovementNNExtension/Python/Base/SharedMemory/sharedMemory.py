

#----- PYTHON ACESS TO SHARED FRAME ------
#pythonCode.py

import mmap
import struct

#SIZE = 1920 * 1080 * 3 + 16

#shm = mmap.mmap(
#    -1,
#    SIZE,
#    tagname="/unreal_nn_shared"
#)





import mmap
import struct
import posix_ipc

##isReady()
##writeReadyFalse()

class UnrealSharedFrame:
    def __init__(self, tagname, size, semMutexName = None):
        self.size = size
        self.tagname = tagname
        self.closed = False

        self.shm = posix_ipc.SharedMemory(tagname)
        self.map = mmap.mmap(self.shm.fd, size)
        self.shm.close_fd()

        print("UnrealSharedFrame Opened", tagname)

        # semaphores (optional)

        self.sem_Mutex = None
        self.hasMutex = False
        if semMutexName:
            self.sem_Mutex = posix_ipc.Semaphore(semMutexName)
            self.hasMutex = True

    



    def isReady(self):
        ##self.DownRead()
        self.map.seek(0)
        flag = struct.unpack("i", self.map.read(4))[0]
        print("UnrealSharedFrame PAGE READY", flag)
        ##self.UpWrite()
        return flag == 1

    def writeReadyFalse(self):
        self.DownMutex()
        self.map.seek(0)
        self.map.write(struct.pack("i", 0))
        self.UpMutex()
        print("Write Ready False: -> ", self.isReady())

    def writeReadyTrue(self):
        self.DownMutex()
        self.map.seek(0)
        self.map.write(struct.pack("i", 1))
        self.UpMutex()
        print("Write Ready True: -> ", self.isReady())

    ##read as uint8
    def read_data_only(self):
        self.DownMutex()
        self.map.seek(4)
        data = self.map.read(self.size - 4)
        self.UpMutex()
        return data
    
    ##read as float 
    def read_data_only_float_array(self):
        self.DownMutex()
        self.map.seek(4)  # nach dem Ready-Flag
        raw = self.map.read(self.size - 4)
        self.UpMutex()

        float_count = len(raw) // 4
        return struct.unpack(f"{float_count}f", raw[:float_count * 4])

    def MaxFloats(self):
        max_bytes = self.size - 4
        return max_bytes // 4 ##// macht int hard statt x.0

    ##expects float values
    def FitDataForMemory(self, values):
        
        
        #deprecated
        #if len(packed) > max_bytes:
        #    self.UpMutex()
        #    raise ValueError("write_data_only_float_array DATA TOO LARGE!")
        
        ##new
        if len(values) > self.MaxFloats():
            print(f"Shared Memory: {len(values)} Floats auf {self.MaxFloats()} gekürzt")
            values = values[:self.MaxFloats()]

        packed = struct.pack(f"{len(values)}f", *values)
        return packed

    def write_data_only_float_array(self, values):
        self.DownMutex()
        self.map.seek(4)  # nach dem Ready-Flag

        

        max_bytes = self.size - 4
        #deprecated
        #if len(packed) > max_bytes:
        #    self.UpMutex()
        #    raise ValueError("write_data_only_float_array DATA TOO LARGE!")
        #if len(values) > self.MaxFloats():
        #    print(f"Shared Memory: {len(values)} Floats auf {self.MaxFloats()} gekürzt")
        #    values = values[:self.MaxFloats()]

        #packed = struct.pack(f"{len(values)}f", *values)

        packed = self.FitDataForMemory(values)
        self.map.write(packed)

        print("NNServer_RequestFinishAvailable shared memory page: write finish")

        # Optional: restlichen Bereich mit Nullen füllen
        remaining = max_bytes - len(packed)
        if remaining > 0:
            self.map.write(b"\x00" * remaining)
        self.UpMutex()

    ## Read as int32 (signed 32-bit integer array)
    def read_data_only_int_array(self):
        self.DownMutex()
        self.map.seek(4)  # after the Ready-Flag
        raw = self.map.read(self.size - 4)
        self.UpMutex()

        int_count = len(raw) // 4
        # Use 'i' for signed 32-bit int, or 'I' for unsigned 32-bit int
        return struct.unpack(f"{int_count}i", raw[:int_count * 4])


    def close(self):
        if self.closed:
            return
        self.closed = True
        self.UpMutex()

        try:
            if hasattr(self, "map") and self.map:
                self.map.close()
                self.map = None
        except:
            pass

        try:
            if hasattr(self, "shm") and self.shm:
                self.shm.close_fd()
                self.shm = None
        except:
            pass


        try:
            # semaphore
            if self.hasMutex and self.sem_Mutex:
                self.sem_Mutex.close()
                self.sem_Mutex = None
                self.hasMutex = False
        except:
            pass


        

    def __del__(self):
        self.close()



    def DownMutex(self):
        if self.sem_Mutex:
            self.sem_Mutex.acquire()   # wartet bis C++ fertig ist

    def UpMutex(self):
        if hasattr(self, 'sem_Mutex') and self.sem_Mutex:
            self.sem_Mutex.release()

