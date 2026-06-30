#include "resourceHandler.h"

#include "genData.h"
#include <miscellaneous/timer.h>

#include <engine/vk_types.h>

#include <engine/vk_initializers.h>
#include <engine/vk_images.h>
#include <engine/vk_pipelines.h>

//variables
glm::vec3 lastCamPos{-9999};

float RH_deltaTime = 1;

//functions
ResourceHandler::ResourceHandler(VkDevice device, VkQueue computeQueue, uint32_t _computeQueueFamily, VmaAllocator& allocator) : _device(device), _computeQueue(computeQueue), _allocator(allocator) {
	//create a command pool for commands submitted to the graphics queue.
	//we also want the pool to allow for resetting of individual command buffers
	VkCommandPoolCreateInfo commandPoolInfo = vkinit::command_pool_create_info(_computeQueueFamily, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
	VkFenceCreateInfo fenceCreateInfo = vkinit::fence_create_info(VK_FENCE_CREATE_SIGNALED_BIT);
	VkSemaphoreCreateInfo semaphoreCreateInfo = vkinit::semaphore_create_info();

	for (int i = 0; i < 2; i++) {
		//cmd
		VK_CHECK(vkCreateCommandPool(_device, &commandPoolInfo, nullptr, &computeFrame[i]._commandPool));

		// allocate the default command buffer that we will use for rendering
		VkCommandBufferAllocateInfo cmdAllocInfo = vkinit::command_buffer_allocate_info(computeFrame[i]._commandPool, 1);

		VK_CHECK(vkAllocateCommandBuffers(_device, &cmdAllocInfo, &computeFrame[i]._mainCommandBuffer));

		//fences && sink
		VK_CHECK(vkCreateFence(_device, &fenceCreateInfo, nullptr, &computeFrame[i]._renderFence));
		VK_CHECK(vkCreateSemaphore(_device, &semaphoreCreateInfo, nullptr, &computeFrame[i]._renderSemaphore));
	}

	//immidiate submit
	VK_CHECK(vkCreateCommandPool(_device, &commandPoolInfo, nullptr, &_immCommandPool));

	VkCommandBufferAllocateInfo cmdAllocInfo = vkinit::command_buffer_allocate_info(_immCommandPool, 1);
	VK_CHECK(vkAllocateCommandBuffers(_device, &cmdAllocInfo, &_immCommandBuffer));

	VK_CHECK(vkCreateFence(_device, &fenceCreateInfo, nullptr, &_immFence));

	//other init functions
	MC_Init();
}

ResourceHandler::~ResourceHandler() {
	MC.flush();
	
		for (int i = 0; i < 2; i++) {
		vkDestroyCommandPool(_device, computeFrame[i]._commandPool, nullptr);

		//destroy sync objects
		vkDestroyFence(_device, computeFrame[i]._renderFence, nullptr);
		vkDestroySemaphore(_device, computeFrame[i]._renderSemaphore, nullptr);

		computeFrame[i]._deletionQueue.flush();
	}

	vkDestroyCommandPool(_device, _immCommandPool, nullptr);
	//destroy sync objects
	vkDestroyFence(_device, _immFence, nullptr);

	_mainDeletionQueue.flush();
}

void ResourceHandler::MC_Init() {
	{//generateTerrain pipeline
        VkShaderModule genShader;
	    TryLoad(vkutil::load_shader_module("worldGen/Vanilla/genTerrain.comp.spv", _device, &genShader), "vanilla genTerrain module");
		VkShaderModule meshShader;
	    TryLoad(vkutil::load_shader_module("worldGen/Vanilla/genMesh.comp.spv", _device, &meshShader), "vanilla genMesh module");

		VkPushConstantRange bufferRange{};
		bufferRange.offset = 0;
		bufferRange.size = sizeof(terrainGenPushConstant);
		bufferRange.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;

	    VkPipelineLayoutCreateInfo pipeline_layout_info = vkinit::pipeline_layout_create_info();
	    pipeline_layout_info.pPushConstantRanges = &bufferRange;
	    pipeline_layout_info.pushConstantRangeCount = 1;
	    pipeline_layout_info.pSetLayouts = nullptr;
	    pipeline_layout_info.setLayoutCount = 0;
	    VK_CHECK(vkCreatePipelineLayout(_device, &pipeline_layout_info, nullptr, &MC.PipelinesLayout));

		//gen
        VkPipelineShaderStageCreateInfo stageinfo{};
	    stageinfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	    stageinfo.pNext = nullptr;
	    stageinfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
	    stageinfo.module = genShader;
	    stageinfo.pName = "main";

		
	    VkComputePipelineCreateInfo computePipelineCreateInfo{};
	    computePipelineCreateInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
	    computePipelineCreateInfo.pNext = nullptr;
	    computePipelineCreateInfo.layout = MC.PipelinesLayout;
	    computePipelineCreateInfo.stage = stageinfo;
	
	    VK_CHECK(vkCreateComputePipelines(_device,VK_NULL_HANDLE,1,&computePipelineCreateInfo, nullptr, &MC.generationPipeline));

		//mesh
		VkPipelineShaderStageCreateInfo stageinfo2{};
	    stageinfo2.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	    stageinfo2.pNext = nullptr;
	    stageinfo2.stage = VK_SHADER_STAGE_COMPUTE_BIT;
	    stageinfo2.module = meshShader;
	    stageinfo2.pName = "main";

		
	    VkComputePipelineCreateInfo computePipelineCreateInfo2{};
	    computePipelineCreateInfo2.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
	    computePipelineCreateInfo2.pNext = nullptr;
	    computePipelineCreateInfo2.layout = MC.PipelinesLayout;
	    computePipelineCreateInfo2.stage = stageinfo2;

	    VK_CHECK(vkCreateComputePipelines(_device,VK_NULL_HANDLE,1,&computePipelineCreateInfo2, nullptr, &MC.meshPipeline));

		//destroy
	    vkDestroyShaderModule(_device, genShader, nullptr);
		vkDestroyShaderModule(_device, meshShader, nullptr);
	    _mainDeletionQueue.push_function([&]() {
	    	vkDestroyPipelineLayout(_device, MC.PipelinesLayout, nullptr);
	    	vkDestroyPipeline(_device, MC.generationPipeline, nullptr);
			vkDestroyPipeline(_device, MC.meshPipeline, nullptr);
	    });
    }
	{//sync structure
		VkEventCreateInfo eventInfo{ VK_STRUCTURE_TYPE_EVENT_CREATE_INFO };
		eventInfo.flags = 0;

		VK_CHECK(vkCreateEvent(_device, &eventInfo, nullptr, &MC.Event_GenerationFinished));
		VK_CHECK(vkCreateEvent(_device, &eventInfo, nullptr, &MC.Event_OffsetSendFinished));

		_mainDeletionQueue.push_function([&]() {
	    	vkDestroyEvent(_device, MC.Event_GenerationFinished, nullptr);
			vkDestroyEvent(_device, MC.Event_OffsetSendFinished, nullptr);
	    });
	}
	{//init buffers
		//creation buffer
		VkBufferDeviceAddressInfo deviceAdressInfo{ .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
		//setting
		MC.settingDataSize = sizeof(GenerationSetting);
		MC.soloVoxelDataSize = sizeof(int) * 2 * chunkMarchingCount;
		MC.voxelDataSize = MC.soloVoxelDataSize * MC.maxBuilder;
		MC.GPU_GenBuffer = create_buffer(
			MC.settingDataSize + MC.voxelDataSize  * 2,
			VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			VMA_MEMORY_USAGE_GPU_ONLY
		);
		deviceAdressInfo.buffer = MC.GPU_GenBuffer.buffer;
		MC.GPU_SettingBufferAddress = vkGetBufferDeviceAddress(_device, &deviceAdressInfo);
		MC.GPU_VoxelBufferAddress = MC.GPU_SettingBufferAddress + MC.settingDataSize;
		//offset GPU
		MC.soloOffsetDataSize = sizeof(int) * chunkMarchingCount;
		MC.offsetDataSize = MC.soloOffsetDataSize * MC.maxBuilder;
		MC.GPU_OffsetBuffer = create_buffer(
			MC.offsetDataSize * 2,
			VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
			VMA_MEMORY_USAGE_GPU_ONLY
		);
		deviceAdressInfo.buffer = MC.GPU_OffsetBuffer.buffer;
		MC.GPU_OffsetOutBufferAddress = vkGetBufferDeviceAddress(_device, &deviceAdressInfo);
		MC.GPU_OffsetInBufferAddress = MC.GPU_OffsetOutBufferAddress + MC.offsetDataSize;
		//offset CPU, I've moved the createBuffer function implementation here so that I can change one flags, this is the only reason
		VkBufferCreateInfo bufferInfo = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
		bufferInfo.pNext = nullptr;
		bufferInfo.size = MC.offsetDataSize;

		bufferInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

		VmaAllocationCreateInfo vmaallocInfo = {};
		vmaallocInfo.usage = VMA_MEMORY_USAGE_CPU_ONLY;
		vmaallocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT; // Add flags for visibility and coherence;

		// allocate the buffer
		VK_CHECK(vmaCreateBuffer(_allocator, &bufferInfo, &vmaallocInfo, &MC.CPU_OffsetBuffer.buffer, &MC.CPU_OffsetBuffer.allocation, &MC.CPU_OffsetBuffer.info));
		
		//the mesh buffer
		MC_Buffers = create_buffer(MC_BufferRepresent.size  * sizeof(Vertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, VMA_MEMORY_USAGE_GPU_ONLY);
		deviceAdressInfo.buffer = MC_Buffers.buffer;
		MC_BuffersAddr = vkGetBufferDeviceAddress(_device, &deviceAdressInfo);

		//others
		drawCommandsBuffers[0] = create_buffer(sizeof(VkDrawIndirectCommand), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_ONLY);
		drawCommandsBuffers[1] = create_buffer(sizeof(VkDrawIndirectCommand), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_ONLY);
	}
	//we need to send the default data for setting to the gpu
	GenerationSetting GenSet{};
	GenSet.coreRadius = 5;
	GenSet.planetRadius = 128; //500 000m radius, so 1 000 000 diameter, so only 5 root node left, 128 for testing for now
	GenSet.volumeThreshold = 8;
	const int temp[] = {151,160,137,91,90,15,131,13,201,95,96,53,194,233,7,225,140,36,103,30,69,142,8,99,37,240,21,10,23,190,6,148,247,120,234,75,0,26,197,62,94,252,219,203,117,35,11,32,57,177,33,88,237,149,56,87,174,20,125,136,171,168,68,175,74,165,71,134,139,48,27,166,77,146,158,231,83,111,229,122,60,211,133,230,220,105,92,41,55,46,245,40,244,102,143,54,65,25,63,161,1,216,80,73,209,76,132,187,208,89,18,169,200,196,135,130,116,188,159,86,164,100,109,198,173,186,3,64,52,217,226,250,124,123,5,202,38,147,118,126,255,82,85,212,207,206,59,227,47,16,58,17,182,189,28,42,223,183,170,213,119,248,152,2,44,154,163,70,221,153,101,155,167,43,172,9,129,22,39,253,19,98,108,110,79,113,224,232,178,185,112,104,218,246,97,228,251,34,242,193,238,210,144,12,191,179,162,241,81,51,145,235,249,14,239,107,49,192,214,31,181,199,106,157,184,84,204,176,115,121,50,45,127,4,150,254,138,236,205,93,222,114,67,29,24,72,243,141,128,195,78,66,215,61,156,180};
    //for (int i = 0; i < 256; ++i) GenSet.permutation_terrain[i] = temp[i];
	std::copy(temp, temp + 256, GenSet.permutation_terrain);

	AllocatedBuffer staging = create_buffer(MC.settingDataSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY);

	//vmaMapMemory(_allocator, MC.CO.allocation, &data);
	void* data;
	vmaMapMemory(_allocator, staging.allocation, &data);
	// copy vertex buffer
	memcpy(data, &GenSet, MC.settingDataSize);
	//unmap
	vmaUnmapMemory(_allocator, staging.allocation);

	immediate_submit([&](VkCommandBuffer cmd) {
		VkBufferCopy copy{ 0 };
		copy.dstOffset = 0;
		copy.srcOffset = 0;
		copy.size = MC.settingDataSize;

		vkCmdCopyBuffer(cmd, staging.buffer, MC.GPU_GenBuffer.buffer, 1, &copy);
	});

	vmaDestroyBuffer(_allocator, staging.buffer, staging.allocation);
			_mainDeletionQueue.push_function([&](){
			vmaDestroyBuffer(_allocator, MC.GPU_GenBuffer.buffer, MC.GPU_GenBuffer.allocation);
			vmaDestroyBuffer(_allocator, MC.GPU_OffsetBuffer.buffer, MC.GPU_OffsetBuffer.allocation);
			vmaDestroyBuffer(_allocator, MC.CPU_OffsetBuffer.buffer, MC.CPU_OffsetBuffer.allocation);
			vmaDestroyBuffer(_allocator, MC_Buffers.buffer, MC_Buffers.allocation);

			vmaDestroyBuffer(_allocator, drawCommandsBuffers[0].buffer, drawCommandsBuffers[0].allocation);
			vmaDestroyBuffer(_allocator, drawCommandsBuffers[1].buffer, drawCommandsBuffers[1].allocation);
	});
}
void ResourceHandler::MarchingCube::flush() {}
void ResourceHandler::MarchingCube::subDevide(glm::vec3 roundPos, int newIndex)
{
	int i = newIndex - 1;
	//calculate distance from the center of this node point to the camera in node point
	if(glm::distance(roundPos  + nodeJump[i], lastCamPos) >= nodeJump[newIndex]) {
		//set in CC the realPosition with the sizeIndex
		calculatedChild.push_back( {roundPos * nodeRealSize[0], newIndex} );
		return;
	}

	//for all child, calculate their pos in node coordonate system
	if(i == 0)
		for(int c = 0; c < 8; c++)
			calculatedChild.push_back( {((childPos[c] * nodeJump[i]) + roundPos) * nodeRealSize[0], i} );
	else
		for(int c = 0; c < 8; c++)
			subDevide((childPos[c] * nodeJump[i]) + roundPos, i);
	return;
}
void ResourceHandler::MarchingCube::update(glm::vec3 _pos) {
		//if we didn't change of chunk, calculated in node coordonate system (at the middle of the node)
    glm::vec3 roundedPos = glm::floor(_pos / nodeRealSize[0]) + .5f;
    if(roundedPos == lastCamPos) return;
    lastCamPos = roundedPos;
		//pass from real coordonate system to root node coordonate system
    _pos = glm::floor(_pos / nodeRealSize[N_ArrayLast]);

		//find near root node
	int zStart = _pos.z - 1, zEnd = _pos.z + 1;
    int yStart = _pos.y - 1, yEnd = _pos.y + 1;
    int xStart = _pos.x - 1, xEnd = _pos.x + 1;

	for(int z = zStart; z <= zEnd; z++)
        for(int y = yStart; y <= yEnd; y++)
            for(int x = xStart; x <= xEnd; x++) {
				//run octree system to find child and add them to list
				//pass root node coordonate system to node coordonate system
				subDevide(glm::vec3(x,y,z) * nodeJump[N_ArrayLast], N_ArrayLast);
			}

//for testing
	//nodesStatusUpdate[0].clear();
	//nodesStatusUpdate[1].clear();

	mtx_update.lock();

	lastCreatedChunk.clear();
	lastDeletedChunk.clear();

//true correct loop this time.
//instead of comparing only w, this one will count if we are finish with this subdivision before incrementing the index that wasn't moving
//it has only one problem, moving from one root node from the other creates inconsistancy, but root nodes needs a lot more logic than what I do right now
	const int values[9] = {1, 8, 64, 512, 4096, 32768, 262144, 2097152, 16777216}; // this is needed so that the counter works correctly, but those number doesn't mean anything outside of that
	if(lastCalculatedChild.size() != 0) {
		//variables
		int LCC_end = lastCalculatedChild.size() - 1;
		int CC_end = calculatedChild.size() - 1;
		
		//cc index is 0 and lcc index is 1
		int indexes[2] = { 0,0 };

		int indexStatic;
		int indexDynamic;
		int sizeToGoTo = 0;
		int sizeCounter = 0;

		//loop
		while (indexes[0] < CC_end || indexes[1] < LCC_end) {
			glm::vec4 nodes[2] = { calculatedChild[indexes[0]], lastCalculatedChild[indexes[1]]};	//place both compared index into an array
			if(nodes[0] == nodes[1]) {	//if they are equal, change nothing
				sizeToGoTo = 0;
				indexes[0]++;
				indexes[1]++;
			}else if (sizeToGoTo == 0) {	//if the last one was equal, or reset the calculation
				indexStatic = (nodes[0].w > nodes[1].w) ? 0 : 1;	//find the static index
				indexDynamic = (nodes[0].w > nodes[1].w) ? 1 : 0;	//find the dynamic index
				sizeToGoTo = values[(int)nodes[indexStatic].w];			//find the final size of the InwardAnalyse
				sizeCounter = 0;									//where we are in the InwardAnalyse, reset
			}else {		//InwardAnalyse
				nodesStatusUpdate[indexDynamic].emplace(terrainGenPushConstant{ .info = nodes[indexDynamic]});	//0 is needed, 1 is useless nodes, this place the correct node in the correct vector
				indexes[indexDynamic]++;	//next one please
				sizeCounter += values[(int)nodes[indexDynamic].w];	//add this node into the size calculation
				if (sizeToGoTo == sizeCounter) {	//reset the calculation
					nodesStatusUpdate[indexStatic].emplace(terrainGenPushConstant{ .info = nodes[indexStatic]});
					indexes[indexStatic]++;
					sizeToGoTo = 0;
				}
			}
		}
	}else	//add all the calculatedChild in workQueue
	for(auto& node : calculatedChild)
		nodesStatusUpdate[0].emplace(terrainGenPushConstant{ .info = node });
		//nodesStatusUpdate[0].insert(nodesStatusUpdate[0].end(), calculatedChild.begin(), calculatedChild.end());

	mtx_update.unlock();

	lastCalculatedChild = calculatedChild;
	calculatedChild.clear();

	//error validation (make sure no error exist)
	/*
	int hadProblem = 0;
	for(const auto& needNod : nodesStatusUpdate[0]) {
		int problemDetected = 0;
		for(const auto& uselessNod : nodesStatusUpdate[1]) if(needNod == uselessNod) problemDetected++;
		if(problemDetected != 0) {
			fmt::print(" sCT:{}", glm::to_string(needNod));
			hadProblem++;
		}
	}
	if(hadProblem != 0)	fmt::print(" Problem at {}\n", glm::to_string(lastCamPos));
	*/
}


void ResourceHandler::immediate_submit(std::function<void(VkCommandBuffer cmd)>&& function) {
	VK_CHECK(vkResetFences(_device, 1, &_immFence));
	VK_CHECK(vkResetCommandBuffer(_immCommandBuffer, 0));

	VkCommandBuffer cmd = _immCommandBuffer;

	VkCommandBufferBeginInfo cmdBeginInfo = vkinit::command_buffer_begin_info(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

	VK_CHECK(vkBeginCommandBuffer(cmd, &cmdBeginInfo));

	function(cmd);

	VK_CHECK(vkEndCommandBuffer(cmd));

	VkCommandBufferSubmitInfo cmdinfo = vkinit::command_buffer_submit_info(cmd);
	VkSubmitInfo2 submit = vkinit::submit_info(&cmdinfo, nullptr, nullptr);

	// submit command buffer to the queue and execute it.
	//  _renderFence will now block until the graphic commands finish execution
	VK_CHECK(vkQueueSubmit2(_computeQueue, 1, &submit, _immFence));

	VK_CHECK(vkWaitForFences(_device, 1, &_immFence, true, 9999999999));
}

//
//Per frame
//
void decodeVoxelData(int encodedData, int &volume, int &distance, int &materialIndex) {
    volume = encodedData & 0xFFF; // Extract the volume
    distance = (encodedData >> 12) & 0x3FF; // Extract the distance
    materialIndex = (encodedData >> 22) & 0x3FF; // Extract the material index
}
void ResourceHandler::run() {
	Timer timer;
	bool doWeNeedNewIndirect = false;
	while (isActive)
	{
		RH_deltaTime = timer.Mark();
		
		if(doWeNeedNewIndirect || !MC.nodesStatusUpdate[1].empty()) {
			//delete every not needed chunks
			while (!MC.nodesStatusUpdate[1].empty()) {
				auto& it = MC.nodesStatusUpdate[1].front();
				if (!MC_BufferRepresent.tryRemove_Info(it.info))
					fmt::println("Failed to remove {}", glm::to_string(it.info));
				MC.lastDeletedChunk.emplace_back(it.info);
				MC.nodesStatusUpdate[1].pop();
			}
			GenerateNewIndirectBuffer();
			doWeNeedNewIndirect = false;
		}

		//calculate cumulative offset needed for chunks
		if(MC.lastTimeGen) {
			//get data about buffer
			VmaAllocationInfo allocInfo{};
			vmaGetAllocationInfo(_allocator, MC.CPU_OffsetBuffer.allocation, &allocInfo);
			// Invalidate the mapped memory range to ensure the GPU sees the updated data
			VkMappedMemoryRange memoryRange = {};
			memoryRange.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
			memoryRange.memory = allocInfo.deviceMemory; // Get the memory from the allocation
			memoryRange.offset = allocInfo.offset; // Get the offset from the allocation
			memoryRange.size = allocInfo.size; // Size of the data written
			vkInvalidateMappedMemoryRanges(_device, 1, &memoryRange);
			//calculate correctly the offset
			void* data;
			vmaMapMemory(_allocator, MC.CPU_OffsetBuffer.allocation, &data);
			unsigned int* offsetData = static_cast<unsigned int*>(data);
			/*for (int workerI = 0; workerI < MC.maxBuilder; workerI++) {	//for all worker
				int workerIndex = workerI * chunkMarchingCount;
				for(int voxelId = 0; voxelId < chunkMarchingCount; voxelId++) {	//for all voxel in this worker
					int volume, distance, materialIndex;
					decodeVoxelData(intData[voxelId + workerIndex], volume, distance, materialIndex);
					if (volume != 0)
						volume++;
				}
			}*/
			for(int numWorker = 0; numWorker < MC.maxBuilder; numWorker++) {
				if(MC.B_Gen.size() == 0) break;
				auto& worker = MC.B_Gen.front();

				int workerIndex = numWorker * chunkMarchingCount;
				int count = 0;
				for(int i = 0; i < chunkMarchingCount; i++) {
					int temp = offsetData[i + workerIndex];
					offsetData[i + workerIndex] = count;
					count += temp;
				}

				//allocate place in mega-buffer
				if (count != 0) {
					worker.genAddress = MC_BufferRepresent.tryAdd(count, worker.info) * sizeof(Vertex);
					if (worker.genAddress == 0)
						fmt::print("[ERROR] not enought place in massive buffer");
					else {
						doWeNeedNewIndirect = true;
						worker.genAddress += MC_BuffersAddr;
					}
					//gestion of data
					MC.lastCreatedChunk.emplace_back(worker.info);
					MC.B_Mesh.push(worker);
				}
				MC.B_Gen.pop();
			}
			//need to do something with the data
			vmaUnmapMemory(_allocator, MC.CPU_OffsetBuffer.allocation);
			
			// Clear the queue
			/*while (!MC.B_Gen.empty()) {
				MC.B_Gen.pop(); // Remove elements from the front
			}*/
		}

	//if we need to create the new draw indirect buffer
		//if(MC.nodesStatusUpdate[1].size() != 0 || MC.lastTimeMesh) GenerateNewIndirectBuffer();

		//do gpu stuff
		compute();
	}
}
void ResourceHandler::compute() {
	computeFrame[computeIndex]._deletionQueue.flush();

	VK_CHECK(vkResetFences(_device, 1, &computeFrame[computeIndex]._renderFence));
	VK_CHECK(vkResetCommandBuffer(computeFrame[computeIndex]._mainCommandBuffer, 0));

	VkCommandBuffer cmd = computeFrame[computeIndex]._mainCommandBuffer;
	VkCommandBufferBeginInfo cmdBeginInfo = vkinit::command_buffer_begin_info(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

	VK_CHECK(vkBeginCommandBuffer(cmd, &cmdBeginInfo));

	compute_MC(cmd);

	VK_CHECK(vkEndCommandBuffer(cmd));

	VkCommandBufferSubmitInfo cmdinfo = vkinit::command_buffer_submit_info(cmd);
	//VkSemaphoreSubmitInfo submitInfo = vkinit::semaphore_submit_info(VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, computeFrame[computeIndex]._renderSemaphore);
	VkSubmitInfo2 submit = vkinit::submit_info(&cmdinfo, nullptr, nullptr);

	VK_CHECK(vkQueueSubmit2(_computeQueue, 1, &submit, computeFrame[computeIndex]._renderFence));

	//vkWaitSemaphores(_device, )
	//all of this should be at the top of this function, but since I need to sink data in gpu and cpu, I need to make sure the data is received and send before I can do calculation to it
	//VK_CHECK(vkWaitSemaphores(_device, &submitInfo, 1000000000));
	VK_CHECK(vkWaitForFences(_device, 1, &computeFrame[computeIndex]._renderFence, true, 1000000000));
	//computeFrame[computeIndex].frameDescriptors.clear_pools(_device);

	computeIndex ^= 1;	//XOR operator, switch the first bit on and off, always 0 or 1
}
void ResourceHandler::compute_MC(VkCommandBuffer cmd) {
	//return if we do not need to do anything
	MC.lastTimeGen = MC.nodesStatusUpdate[0].size() != 0;
	MC.lastTimeMesh = MC.B_Mesh.size() != 0;

/*
typedef struct VkDependencyInfo {
    VkStructureType                  sType;
    const void*                      pNext;
    VkDependencyFlags                dependencyFlags;
    uint32_t                         memoryBarrierCount;
    const VkMemoryBarrier2*          pMemoryBarriers;
    uint32_t                         bufferMemoryBarrierCount;
    const VkBufferMemoryBarrier2*    pBufferMemoryBarriers;
    uint32_t                         imageMemoryBarrierCount;
    const VkImageMemoryBarrier2*     pImageMemoryBarriers;
} VkDependencyInfo;
typedef struct VkMemoryBarrier2 {
    VkStructureType          sType;
    const void*              pNext;
    VkPipelineStageFlags2    srcStageMask;
    VkAccessFlags2           srcAccessMask;
    VkPipelineStageFlags2    dstStageMask;
    VkAccessFlags2           dstAccessMask;
} VkMemoryBarrier2;
*/
	
	//variable initialization
	const VkMemoryBarrier2 TrCo{
	    VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, // Correct structure type for VkMemoryBarrier2
	    nullptr,
	    VK_PIPELINE_STAGE_2_TRANSFER_BIT,    // Source stage: transfer
	    VK_ACCESS_2_TRANSFER_WRITE_BIT,      // Source access: write
	    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, // Destination stage: compute
	    VK_ACCESS_2_SHADER_READ_BIT          // Destination access: read
	};
	const VkDependencyInfo importInfo{
	    VK_STRUCTURE_TYPE_DEPENDENCY_INFO,   // Correct structure type for VkDependencyInfo
	    nullptr,
	    0,                                    // No memory barriers (if you are using only memory barriers)
	    1,                                    // One memory barrier
	    &TrCo,                                // Pointer to the memory barrier
	    0,                                    // No buffer memory barriers
	    nullptr,                              // Pointer to buffer memory barriers
	    0,                                    // No image memory barriers
	    nullptr                               // Pointer to image memory barriers
	};

	const VkMemoryBarrier2 CoTr{
	    VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, // Correct structure type for VkMemoryBarrier2
	    nullptr,
	    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, // Source stage: compute shader
	    VK_ACCESS_2_SHADER_WRITE_BIT,           // Source access: write
	    VK_PIPELINE_STAGE_2_TRANSFER_BIT,       // Destination stage: transfer
	    VK_ACCESS_2_TRANSFER_READ_BIT           // Destination access: read
	};
	const VkDependencyInfo exportInfo{
	    VK_STRUCTURE_TYPE_DEPENDENCY_INFO,      // Correct structure type for VkDependencyInfo
	    nullptr,
	    0,                                       // No memory barriers (if you are using only memory barriers)
	    1,                                       // One memory barrier
	    &CoTr,                                   // Pointer to the memory barrier
	    0,                                       // No buffer memory barriers
	    nullptr,                                 // Pointer to buffer memory barriers
	    0,                                       // No image memory barriers
	    nullptr                                  // Pointer to image memory barriers
	};


	if(MC.lastTimeMesh) { //send now added offset data to gpu
		// Define the copy region
		VkBufferCopy2 copyRegion = { .sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2 };
		copyRegion.srcOffset = 0;
		copyRegion.dstOffset = MC.offsetDataSize;
		copyRegion.size = MC.offsetDataSize; // Size of the data to copy, one builder
		// Create VkCopyBufferInfo2 structure
		VkCopyBufferInfo2 copyBufferInfo = { .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2 };
		copyBufferInfo.srcBuffer = MC.CPU_OffsetBuffer.buffer;
		copyBufferInfo.dstBuffer = MC.GPU_OffsetBuffer.buffer;
		copyBufferInfo.regionCount = 1; // Number of regions to copy
		copyBufferInfo.pRegions = &copyRegion; // Pointer to the copy region
		vkCmdCopyBuffer2(cmd, &copyBufferInfo);

		vkCmdSetEvent2(cmd, MC.Event_OffsetSendFinished, &importInfo);
	}

	if(MC.lastTimeGen) { //generate data in gpu
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, MC.generationPipeline);
		MC.mtx_update.lock();	//lock the mtx_update if we need to generate chunks, so to not have data race in the queue
		for(int i = 0; i < MC.maxBuilder; i++) {	//limit the number of calculatable chunk at the same time to only 6 for the moment, need to add a setting for it
			//get the new build to do
			if(MC.nodesStatusUpdate[0].size() == 0) break;
			auto build = MC.nodesStatusUpdate[0].front();
			//set the push data
			build.genAddress = MC.GPU_SettingBufferAddress;	//address of setting data
			build.voxelAddress = MC.GPU_VoxelBufferAddress + (MC.soloVoxelDataSize * i) + MC.voxelDataSize * computeIndex;	//address of voxel data, select the correct position of the worker, then switch between two different section of the voxel buffer if the first is used
			build.offsetAddress = MC.GPU_OffsetOutBufferAddress + (MC.soloOffsetDataSize * i);	//aadress of offset data, select the correct position based on the worker

			//the commands
			vkCmdPushConstants(cmd, MC.PipelinesLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(terrainGenPushConstant), &build);
			vkCmdDispatch(cmd, 4, 4, 4);	//so that the gen is exactly 32x32x32
			//manage the queue, to place it correctly
			MC.B_Gen.emplace(build);
			MC.nodesStatusUpdate[0].pop();
		}
		MC.mtx_update.unlock();
		vkCmdSetEvent2(cmd, MC.Event_GenerationFinished, &exportInfo);
	}

	if(MC.lastTimeMesh) { //generate the final meshes
		vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, MC.meshPipeline);
		vkCmdWaitEvents2(cmd, 1, &MC.Event_OffsetSendFinished, &importInfo);

		glm::vec4 lastCall{0.0f};

		for (int i = 0; i < MC.maxBuilder; i++) {
			if (MC.B_Mesh.size() == 0) break;
			auto build = MC.B_Mesh.front();
			//set the push data
			build.offsetAddress -= MC.GPU_OffsetOutBufferAddress;	//move the offset buffer address out of the out section
			build.offsetAddress += MC.GPU_OffsetInBufferAddress;	//move the offset buffer address into of the in section

			//the commands
			vkCmdPushConstants(cmd, MC.PipelinesLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(terrainGenPushConstant), &build);
			vkCmdDispatch(cmd, 4, 4, 4);	//so that the gen is exactly 32x32x32
			//manage the queue, to place it correctly

			lastCall = build.info;
			MC.B_Mesh.pop();
		}

		MC.lastOfAllCall.emplace_back(lastCall);

		//vkCmdSetEvent2(cmd, MC.Event_OffsetSendFinished, &dependencyInfo);
	}

	if(MC.lastTimeGen) { //send data to cpu
		vkCmdWaitEvents2(cmd, 1, &MC.Event_GenerationFinished, &exportInfo);
		// Define the copy region
		VkBufferCopy2 copyRegion = { .sType = VK_STRUCTURE_TYPE_BUFFER_COPY_2 };
		copyRegion.srcOffset = 0;
		copyRegion.dstOffset = 0;
		copyRegion.size = MC.offsetDataSize; // Size of the data to copy, one builder
		// Create VkCopyBufferInfo2 structure
		VkCopyBufferInfo2 copyBufferInfo = { .sType = VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2 };
		copyBufferInfo.srcBuffer = MC.GPU_OffsetBuffer.buffer;
		copyBufferInfo.dstBuffer = MC.CPU_OffsetBuffer.buffer;
		copyBufferInfo.regionCount = 1; // Number of regions to copy
		copyBufferInfo.pRegions = &copyRegion; // Pointer to the copy region
		vkCmdCopyBuffer2(cmd, &copyBufferInfo);
	}

	//vkCmdWaitEvents2(cmd, 1, &MC.Event_OffsetSendFinished, &dependencyInfo);
}
/*
	for the data structure that will store every buffer size and address in the cpu, I will use a list, then auto it = std::next(lst.begin(), 2); lst.insert(it, 99); it = std::next(lst.begin(), 3); lst.erase(it);
	since a list is really quick it seems for data incertion in the middle
	the rest of the algorithm is the same as the one I envision
*/


//
//Miscellaneous
//
void ResourceHandler::GenerateNewIndirectBuffer() {
	//start gesgghsef
	drawCommandsController.lock();
	drawCommands.clear();
	for(const auto& it : MC_BufferRepresent.representation) {
		VkDrawIndirectCommand command{ .instanceCount = 1, .firstInstance = 0 };
		command.firstVertex = it.address; //* sizeof(Vertex);
		command.vertexCount = it.size;

		drawCommands.push_back(command);
	}

	//send it to the buffer
	int index = drawCommandsIndex ^ 1;	//XOR operator, switch the first bit on and off, always 0 or 1

	//destroy the buffer and recreate the buffer
	vmaDestroyBuffer(_allocator, drawCommandsBuffers[index].buffer, drawCommandsBuffers[index].allocation);
	drawCommandsBuffers[index] = create_buffer(drawCommands.size() * sizeof(VkDrawIndirectCommand), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_ONLY);
		
	//now copy
	// Map the buffer memory
	void* data;
	vmaMapMemory(_allocator, drawCommandsBuffers[index].allocation, &data);
	// Copy the data to the buffer
	memcpy(data, drawCommands.data(), sizeof(VkDrawIndirectCommand) * drawCommands.size());
	// Unmap the buffer memory
	vmaUnmapMemory(_allocator, drawCommandsBuffers[index].allocation);

	drawCommandsIndex = index;
	drawCommandsController.unlock();
}

AllocatedBuffer ResourceHandler::create_buffer(size_t allocSize, VkBufferUsageFlags usage, VmaMemoryUsage memoryUsage)
{
	// allocate buffer
	VkBufferCreateInfo bufferInfo = {.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
	bufferInfo.pNext = nullptr;
	bufferInfo.size = allocSize;

	bufferInfo.usage = usage;

	VmaAllocationCreateInfo vmaallocInfo = {};
	vmaallocInfo.usage = memoryUsage;
	vmaallocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;
	AllocatedBuffer newBuffer;

	// allocate the buffer
	VK_CHECK(vmaCreateBuffer(_allocator, &bufferInfo, &vmaallocInfo, &newBuffer.buffer, &newBuffer.allocation, &newBuffer.info));

	return newBuffer;
}