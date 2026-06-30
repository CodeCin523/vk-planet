#pragma once

#include <queue>
#include <mutex>
#include <list>
//#include <cstdint>
#include "engine/vk_types.h"

//temp
#include <glm/gtx/string_cast.hpp>

struct terrainGenPushConstant {
    glm::vec4 info;
    VkDeviceAddress genAddress;
    VkDeviceAddress voxelAddress;
    VkDeviceAddress offsetAddress;
};

enum WorkState {
    toInit,
    toCPU1,
    toCPU2,
    toCPU3,
    toGPU1,
    toGPU2,
    toGPU3,
    toEnd,
    toRestart
};

struct ComputeData {
	VkCommandPool _commandPool;
	VkCommandBuffer _mainCommandBuffer;

	VkSemaphore /*_swapchainSemaphore,*/ _renderSemaphore;
	VkFence _renderFence;

	//DescriptorAllocatorGrowable _frameDescriptors;

	DeletionQueue _deletionQueue;
};

struct MassiveBuffer {
    //since we use a uint32_t, we can have a maximum of 4GB
    struct Object { uint32_t address, size; glm::vec4 info; };
    uint32_t size;
    std::list<Object> representation;
    std::vector<glm::vec4> incideChoises{};

    std::vector<glm::vec4> overlaps{};
    std::vector<glm::vec4> orders{};

    MassiveBuffer(int _size) {
        representation.emplace_back( Object{0,1, glm::vec4(99)} );  /*init to 0,0 so that the next logics works perfectly*/
        size = _size;
    }
    //try to add this size to the buffer representation, if we cannot find a place, return 0, otherwise return the address
    uint32_t tryAdd(uint32_t _size, glm::vec4 info) {
        //needed variables
        int i = 0; uint32_t lastObjEnd = 0;
        //for loop to find the index needed
        for(const auto& obj : representation) {
            //if the end of the last minus the start of the new has a bigger gaps than size, we find the spot
            if(obj.address - lastObjEnd > _size) {
                incideChoises.push_back(info);
                break;
            };  //we find the index we need to place it at, between those two
            lastObjEnd = obj.address + obj.size;

            i++;
        }
        //now, if their wheren't one find, the index will be the same as the size of the list, this pieces of code will make it so that, we verify if we have the place at the end of the buffer, if we have, then we can continue with the code
        if (i == representation.size() && /*lastObjEnd - size <= _size*/ lastObjEnd + _size >= size) {
            return 0;
        }    //need to check if there is place at the end of it, if not return false
    
        //place the new object at the correct index
        std::list<Object>::iterator it = representation.begin();
        std::advance(it, i);
        representation.insert(it, Object{lastObjEnd, _size, info});
        return lastObjEnd;
    }
    //try to remove at the address given, if not sucessful, return false
    bool tryRemove_Addr(uint32_t _address) {
        //get the current size for later comparation
        size_t initialSize = representation.size();

        //try to remove
        representation.remove_if([_address](const Object& obj){
            return obj.address == _address;
        });

        //give the correct result
        return initialSize != representation.size();
    }
    //try to remove at the info given, if not sucessful, return false
    bool tryRemove_Info(glm::vec4 _info) {
        //get the current size for later comparation
        size_t initialSize = representation.size();

        //try to remove
        representation.remove_if([_info](const Object& obj){
            return obj.info == _info;
        });

        //give the correct result
        return initialSize != representation.size();
    }

    //debug
    int check_OverlapsOrder() {
        overlaps.clear();
        orders.clear();

        int hasOverlaps = 0;
        int hasOrdered = 0;

        unsigned int lastAddress = 0;
        glm::vec4 lastInfo{99};
        for (auto it1 = representation.begin(); it1 != representation.end(); ++it1) {
            //check for order
            if(it1->address<lastAddress) {
                orders.push_back(lastInfo);
                orders.push_back(it1->info);
                ++hasOrdered;
            }

            //check for overlaps
            for (auto it2 = std::next(it1); it2 != representation.end(); ++it2) {
                //max(a2, b2) - min(a1, b1) < (a2 - a1) + (b2 - b1)
                if(std::max(it1->address + it1->size, it2->address + it2->size) - std::min(it1->address, it2->address) < it1->size + it2->size) {
                    overlaps.push_back(it1->info);
                    overlaps.push_back(it2->info);
                    ++hasOverlaps;
                }
            }

            //for order stuff
            lastAddress = it1->address;
            lastInfo = it1->info;
        }

        //so 3 if all problem, 2 if order problem, 1 if overlaps problem, 0 if no problem
        int result = 0;
        if(hasOrdered != 0) result +=2;
        if(hasOverlaps != 0) result += 1;
        return result;
    }
};
class ResourceHandler {
public:
    ResourceHandler(VkDevice device, VkQueue computeQueue, uint32_t _computeQueueFamily, VmaAllocator& allocator); //vma needed to alocate buffer without problem
    ~ResourceHandler();

    //void initPipelines();
    //void initBuffers();
    void MC_Init();

    void immediate_submit(std::function<void(VkCommandBuffer cmd)>&& function);

    //void update_ChunkHandler(glm::vec3 _pos);
    bool isActive = true;
    void run();
    void compute();
    void compute_MC(VkCommandBuffer cmd);

    void GenerateNewIndirectBuffer();


    AllocatedBuffer create_buffer(size_t allocSize, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage);
    //void destroy_buffer(const AllocatedBuffer& buffer);

private: //common variables
    VkDevice _device;
    VkQueue _computeQueue;
    VmaAllocator& _allocator;

    int computeIndex{0};
    ComputeData computeFrame[2]; 

    DeletionQueue _mainDeletionQueue;

    	// immediate submit structures
    VkFence _immFence;
    VkCommandBuffer _immCommandBuffer;
    VkCommandPool _immCommandPool;

public: //marching cube
    struct MarchingCube {
    //function
        void flush();

        std::mutex mtx_update; // Mutex for protecting shared data
        void update(glm::vec3 _pos);
        void subDevide(glm::vec3 roundPos, int newIndex);

    //variables
        //constant
        const glm::vec3 childPos[8] {
            {0, 0, 0},
            {1, 0, 0},
            {0, 1, 0},
            {1, 1, 0},

            {0, 0, 1},
            {1, 0, 1},
            {0, 1, 1},
            {1, 1, 1},
        };

        //pipelines
        VkPipelineLayout PipelinesLayout;
	    VkPipeline generationPipeline;
	    VkPipeline meshPipeline;
        //wait structure
        VkEvent Event_GenerationFinished;
        VkEvent Event_OffsetSendFinished;

        //node management
        std::vector<glm::vec4> calculatedChild{};
        std::vector<glm::vec4> lastCalculatedChild{};
        std::vector<glm::vec4> lastDeletedChunk{};
        std::vector<glm::vec4> lastCreatedChunk{};

        //buffer
        size_t settingDataSize;
        size_t soloVoxelDataSize;
        size_t voxelDataSize;
        AllocatedBuffer GPU_GenBuffer;  //combine of setting and voxel data
        VkDeviceAddress GPU_SettingBufferAddress;
        VkDeviceAddress GPU_VoxelBufferAddress;
        //const int numVoxel = 32*32*32;
        size_t soloOffsetDataSize;
        size_t offsetDataSize;
        AllocatedBuffer GPU_OffsetBuffer;
        VkDeviceAddress GPU_OffsetOutBufferAddress;
        VkDeviceAddress GPU_OffsetInBufferAddress;
        AllocatedBuffer CPU_OffsetBuffer;

        //builder
        int maxBuilder = 6;
        //int maxBuilderTimeOfExecute = 2;
        //struct Builder{ glm::vec4 info; VkDeviceAddress voxelData, offsetData, a; };
        std::queue<terrainGenPushConstant> nodesStatusUpdate[2]; //0 is needed, 1 is useless nodes
        std::queue<terrainGenPushConstant> B_Gen;
        //std::queue<Builder> B_Add;
        std::queue<terrainGenPushConstant> B_Mesh;
        bool lastTimeGen = false;
        bool lastTimeMesh = false;

        std::vector<glm::vec4> lastOfAllCall{};
    } MC;
    
    std::mutex drawCommandsController;
    std::vector<VkDrawIndirectCommand> drawCommands{};
    AllocatedBuffer drawCommandsBuffers[2];
    int drawCommandsIndex = 0;

    MassiveBuffer MC_BufferRepresent{int(1073741824 / sizeof(Vertex))};
    AllocatedBuffer MC_Buffers;                     //buffer that hold all of the result, the chunks, the vertices
    VkDeviceAddress MC_BuffersAddr;

    //need to implement the function that will build the draw buffer, since 
};