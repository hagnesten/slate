#include "host/vulkan/vulkan.h"
#include "base/memory/memory.h"

#if defined ( __linux__ )

const char* const vk::call_names [ static_cast < int32_t > ( call::count ) ] = {
	"vkCreateInstance", "vkDestroyInstance", "vkEnumeratePhysicalDevices", "vkGetPhysicalDeviceProperties", "vkGetPhysicalDeviceQueueFamilyProperties", "vkGetPhysicalDeviceMemoryProperties",
	"vkCreateDevice", "vkDestroyDevice", "vkGetDeviceQueue", "vkCreateBuffer", "vkDestroyBuffer", "vkGetBufferMemoryRequirements", "vkAllocateMemory", "vkFreeMemory",
	"vkBindBufferMemory", "vkMapMemory", "vkUnmapMemory", "vkCreateShaderModule", "vkDestroyShaderModule", "vkCreateDescriptorSetLayout", "vkDestroyDescriptorSetLayout",
	"vkCreatePipelineLayout", "vkDestroyPipelineLayout", "vkCreateComputePipelines", "vkDestroyPipeline", "vkCreateDescriptorPool", "vkDestroyDescriptorPool", "vkResetDescriptorPool",
	"vkAllocateDescriptorSets", "vkUpdateDescriptorSets", "vkCreateCommandPool", "vkDestroyCommandPool", "vkAllocateCommandBuffers", "vkBeginCommandBuffer", "vkEndCommandBuffer",
	"vkResetCommandBuffer", "vkCmdBindPipeline", "vkCmdBindDescriptorSets", "vkCmdDispatch", "vkCmdCopyBuffer", "vkQueueSubmit", "vkCreateFence", "vkDestroyFence", "vkWaitForFences",
	"vkResetFences", "vkDeviceWaitIdle"
};

host::vulkan_state host::vulkan_now;

void* host::vulkan_call ( vk::call which ) {
	return vulkan_now.calls [ static_cast < int32_t > ( which ) ];
}

bool host::vulkan_open ( bool software ) {
	vulkan_close ( );
	vulkan_now.library = dlopen ( "libvulkan.so.1", 2 );

	if ( !vulkan_now.library )
		return false;

	for ( int32_t i = 0; i < static_cast < int32_t > ( vk::call::count ); i++ ) {
		vulkan_now.calls [ i ] = dlsym ( vulkan_now.library, vk::call_names [ i ] );

		if ( !vulkan_now.calls [ i ] )
			return false;
	}

	vk::app application;
	vk::instance_create made;

	application.name = "Slate";
	application.engine = "Slate";
	application.api = 1u << 22;
	made.application = &application;

	if ( reinterpret_cast < int32_t ( * ) ( const vk::instance_create*, const void*, void** ) > ( vulkan_call ( vk::call::create_instance ) ) ( &made, nullptr, &vulkan_now.instance ) != 0 )
		return false;

	void* devices [ 16 ] = { };
	uint32_t count = 16;

	reinterpret_cast < int32_t ( * ) ( void*, uint32_t*, void** ) > ( vulkan_call ( vk::call::enumerate_devices ) ) ( vulkan_now.instance, &count, devices );

	int32_t chosen = -1;
	int32_t rank = -1;

	for ( uint32_t i = 0; i < count && i < 16; i++ ) {
		uint8_t properties [ 1024 ] = { };
		uint32_t kind = 0;

		reinterpret_cast < void ( * ) ( void*, void* ) > ( vulkan_call ( vk::call::device_properties ) ) ( devices [ i ], properties );
		base::copy ( &kind, properties + 16, 4 );

		int32_t score = software ? ( kind == vk::device_cpu ? 2 : -1 ) : ( kind == vk::device_discrete ? 3 : kind == vk::device_cpu ? -1 : 2 );

		if ( score > rank ) {
			rank = score;
			chosen = static_cast < int32_t > ( i );
			base::copy ( vulkan_now.name, properties + 20, 255 );
		}
	}

	if ( chosen < 0 || rank < 0 )
		return false;

	vulkan_now.physical = devices [ chosen ];

	vk::family families [ 16 ];
	uint32_t family_count = 16;
	bool found = false;

	reinterpret_cast < void ( * ) ( void*, uint32_t*, vk::family* ) > ( vulkan_call ( vk::call::family_properties ) ) ( vulkan_now.physical, &family_count, families );

	for ( uint32_t i = 0; i < family_count && i < 16 && !found; i++ ) {
		if ( families [ i ].flags & vk::compute_queue ) {
			vulkan_now.family = i;
			found = true;
		}
	}

	if ( !found )
		return false;

	reinterpret_cast < void ( * ) ( void*, vk::memory_properties* ) > ( vulkan_call ( vk::call::memory_properties_of ) ) ( vulkan_now.physical, &vulkan_now.memory );

	float priority = 1.0f;
	vk::queue_create queue;
	vk::device_create device;

	queue.family = vulkan_now.family;
	queue.count = 1;
	queue.priorities = &priority;
	device.queue_count = 1;
	device.queues = &queue;

	if ( reinterpret_cast < int32_t ( * ) ( void*, const vk::device_create*, const void*, void** ) > ( vulkan_call ( vk::call::create_device ) ) ( vulkan_now.physical, &device, nullptr, &vulkan_now.device ) != 0 )
		return false;

	reinterpret_cast < void ( * ) ( void*, uint32_t, uint32_t, void** ) > ( vulkan_call ( vk::call::get_queue ) ) ( vulkan_now.device, vulkan_now.family, 0, &vulkan_now.queue );

	vk::command_pool_create pool;
	vk::command_allocate commands;
	vk::fence_create fence;
	vk::pool_size sizes [ 2 ] = { { vk::uniform_buffer, 64 }, { vk::storage_buffer, 640 } };
	vk::pool_create sets;

	pool.flags = vk::reset_buffers;
	pool.family = vulkan_now.family;
	sets.max_sets = 64;
	sets.size_count = 2;
	sets.sizes = sizes;

	if ( reinterpret_cast < int32_t ( * ) ( void*, const vk::command_pool_create*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::create_command_pool ) ) ( vulkan_now.device, &pool, nullptr, &vulkan_now.command_pool ) != 0 )
		return false;

	commands.pool = vulkan_now.command_pool;

	if ( reinterpret_cast < int32_t ( * ) ( void*, const vk::command_allocate*, void** ) > ( vulkan_call ( vk::call::allocate_commands ) ) ( vulkan_now.device, &commands, &vulkan_now.commands ) != 0 )
		return false;

	if ( reinterpret_cast < int32_t ( * ) ( void*, const vk::fence_create*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::create_fence ) ) ( vulkan_now.device, &fence, nullptr, &vulkan_now.fence ) != 0 )
		return false;

	return reinterpret_cast < int32_t ( * ) ( void*, const vk::pool_create*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::create_pool ) ) ( vulkan_now.device, &sets, nullptr, &vulkan_now.pool ) == 0;
}

void host::vulkan_close ( ) {
	if ( vulkan_now.device ) {
		reinterpret_cast < int32_t ( * ) ( void* ) > ( vulkan_call ( vk::call::wait_idle ) ) ( vulkan_now.device );

		if ( vulkan_now.pool )
			reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::destroy_pool ) ) ( vulkan_now.device, vulkan_now.pool, nullptr );

		if ( vulkan_now.fence )
			reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::destroy_fence ) ) ( vulkan_now.device, vulkan_now.fence, nullptr );

		if ( vulkan_now.command_pool )
			reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::destroy_command_pool ) ) ( vulkan_now.device, vulkan_now.command_pool, nullptr );

		reinterpret_cast < void ( * ) ( void*, const void* ) > ( vulkan_call ( vk::call::destroy_device ) ) ( vulkan_now.device, nullptr );
	}

	if ( vulkan_now.instance )
		reinterpret_cast < void ( * ) ( void*, const void* ) > ( vulkan_call ( vk::call::destroy_instance ) ) ( vulkan_now.instance, nullptr );

	void* library = vulkan_now.library;

	vulkan_now = vulkan_state { };
	vulkan_now.library = library;
}

void host::vulkan_release ( void* object ) {
	if ( !object || !vulkan_now.device )
		return;

	uint32_t kind = *static_cast < uint32_t* > ( object );

	if ( kind == vulkan_buffer { }.kind ) {
		vulkan_buffer* buffer = static_cast < vulkan_buffer* > ( object );

		if ( buffer->mapped )
			reinterpret_cast < void ( * ) ( void*, uint64_t ) > ( vulkan_call ( vk::call::unmap_memory ) ) ( vulkan_now.device, buffer->memory );

		reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::destroy_buffer ) ) ( vulkan_now.device, buffer->buffer, nullptr );
		reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::free_memory ) ) ( vulkan_now.device, buffer->memory, nullptr );
		delete buffer;
	}

	if ( kind == vulkan_kernel { }.kind ) {
		vulkan_kernel* kernel = static_cast < vulkan_kernel* > ( object );

		reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::destroy_pipeline ) ) ( vulkan_now.device, kernel->pipeline, nullptr );
		reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::destroy_pipeline_layout ) ) ( vulkan_now.device, kernel->layout, nullptr );
		reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::destroy_set_layout ) ) ( vulkan_now.device, kernel->set_layout, nullptr );
		reinterpret_cast < void ( * ) ( void*, uint64_t, const void* ) > ( vulkan_call ( vk::call::destroy_module ) ) ( vulkan_now.device, kernel->module, nullptr );
		delete kernel;
	}
}

void* host::vulkan_kernel_make ( const uint8_t* code, int32_t size ) {
	if ( !vulkan_now.device || size < 24 || size % 4 )
		return nullptr;

	const uint32_t* words = reinterpret_cast < const uint32_t* > ( code );
	vulkan_kernel* made = new vulkan_kernel;
	vk::module_create module;
	vk::set_binding bindings [ 10 ];
	vk::set_layout_create set;
	vk::pipeline_layout_create layout;
	vk::compute_create pipeline;

	made->reads = 8;
	module.size = static_cast < size_t > ( size );
	module.code = words;

	for ( int32_t i = 0; i < made->reads + 2; i++ ) {
		bindings [ i ].binding = static_cast < uint32_t > ( i );
		bindings [ i ].kind = i == 0 ? vk::uniform_buffer : vk::storage_buffer;
	}

	set.count = static_cast < uint32_t > ( made->reads + 2 );
	set.bindings = bindings;

	bool fine = reinterpret_cast < int32_t ( * ) ( void*, const vk::module_create*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::create_module ) ) ( vulkan_now.device, &module, nullptr, &made->module ) == 0;

	fine = fine && reinterpret_cast < int32_t ( * ) ( void*, const vk::set_layout_create*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::create_set_layout ) ) ( vulkan_now.device, &set, nullptr, &made->set_layout ) == 0;
	layout.set_count = 1;
	layout.sets = &made->set_layout;
	fine = fine && reinterpret_cast < int32_t ( * ) ( void*, const vk::pipeline_layout_create*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::create_pipeline_layout ) ) ( vulkan_now.device, &layout, nullptr, &made->layout ) == 0;
	pipeline.stage.module = made->module;
	pipeline.stage.name = "main";
	pipeline.layout = made->layout;
	fine = fine && reinterpret_cast < int32_t ( * ) ( void*, uint64_t, uint32_t, const vk::compute_create*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::create_pipelines ) ) ( vulkan_now.device, 0, 1, &pipeline, nullptr, &made->pipeline ) == 0;

	if ( !fine ) {
		vulkan_release ( made );

		return nullptr;
	}

	return made;
}

bool host::vulkan_buffer_make ( vulkan_buffer*& out, const void* data, int32_t bytes, uint32_t usage ) {
	vk::buffer_create info;
	vk::requirements needs = { };
	vk::memory_allocate memory;
	int32_t index = -1;

	out = nullptr;

	if ( !vulkan_now.device || bytes < 1 )
		return false;

	vulkan_buffer* made = new vulkan_buffer;

	info.size = static_cast < uint64_t > ( bytes );
	info.usage = usage | vk::usage_copy_from | vk::usage_copy_to;
	made->bytes = bytes;

	if ( reinterpret_cast < int32_t ( * ) ( void*, const vk::buffer_create*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::create_buffer ) ) ( vulkan_now.device, &info, nullptr, &made->buffer ) != 0 ) {
		delete made;

		return false;
	}

	reinterpret_cast < void ( * ) ( void*, uint64_t, vk::requirements* ) > ( vulkan_call ( vk::call::buffer_requirements ) ) ( vulkan_now.device, made->buffer, &needs );

	for ( uint32_t i = 0; i < vulkan_now.memory.type_count && index < 0; i++ )
		if ( ( needs.bits & ( 1u << i ) ) && ( vulkan_now.memory.types [ i ].flags & ( vk::host_visible | vk::host_coherent ) ) == ( vk::host_visible | vk::host_coherent ) )
			index = static_cast < int32_t > ( i );

	memory.size = needs.size;
	memory.index = static_cast < uint32_t > ( index );

	bool fine = index >= 0 && reinterpret_cast < int32_t ( * ) ( void*, const vk::memory_allocate*, const void*, uint64_t* ) > ( vulkan_call ( vk::call::allocate_memory ) ) ( vulkan_now.device, &memory, nullptr, &made->memory ) == 0;

	fine = fine && reinterpret_cast < int32_t ( * ) ( void*, uint64_t, uint64_t, uint64_t ) > ( vulkan_call ( vk::call::bind_memory ) ) ( vulkan_now.device, made->buffer, made->memory, 0 ) == 0;
	fine = fine && reinterpret_cast < int32_t ( * ) ( void*, uint64_t, uint64_t, uint64_t, uint32_t, void** ) > ( vulkan_call ( vk::call::map_memory ) ) ( vulkan_now.device, made->memory, 0, vk::whole, 0, &made->mapped ) == 0;

	if ( !fine ) {
		vulkan_release ( made );

		return false;
	}

	if ( data )
		base::copy ( made->mapped, data, static_cast < size_t > ( bytes ) );
	else
		base::fill ( made->mapped, 0, static_cast < size_t > ( bytes ) );

	out = made;

	return true;
}

bool host::vulkan_begin ( ) {
	vk::command_begin begin;

	reinterpret_cast < int32_t ( * ) ( void*, uint32_t ) > ( vulkan_call ( vk::call::reset_commands ) ) ( vulkan_now.commands, 0 );

	return reinterpret_cast < int32_t ( * ) ( void*, const vk::command_begin* ) > ( vulkan_call ( vk::call::begin_commands ) ) ( vulkan_now.commands, &begin ) == 0;
}

bool host::vulkan_finish ( ) {
	vk::submit work;

	if ( reinterpret_cast < int32_t ( * ) ( void* ) > ( vulkan_call ( vk::call::end_commands ) ) ( vulkan_now.commands ) != 0 )
		return false;

	work.command_count = 1;
	work.commands = &vulkan_now.commands;
	reinterpret_cast < int32_t ( * ) ( void*, uint32_t, const uint64_t* ) > ( vulkan_call ( vk::call::reset_fences ) ) ( vulkan_now.device, 1, &vulkan_now.fence );

	if ( reinterpret_cast < int32_t ( * ) ( void*, uint32_t, const vk::submit*, uint64_t ) > ( vulkan_call ( vk::call::queue_submit ) ) ( vulkan_now.queue, 1, &work, vulkan_now.fence ) != 0 )
		return false;

	return reinterpret_cast < int32_t ( * ) ( void*, uint32_t, const uint64_t*, uint32_t, uint64_t ) > ( vulkan_call ( vk::call::wait_fences ) ) ( vulkan_now.device, 1, &vulkan_now.fence, 1, 10000000000ull ) == 0;
}

bool host::vulkan_run ( vulkan_kernel* kernel, vulkan_buffer* constants, vulkan_buffer* const* reads, int32_t read_count, vulkan_buffer* target, int32_t groups ) {
	vk::set_allocate allocate;
	vk::buffer_range ranges [ 10 ];
	vk::set_write writes [ 10 ];
	uint64_t set = 0;

	if ( !kernel || !constants || !target || groups < 1 || read_count > 8 )
		return false;

	reinterpret_cast < int32_t ( * ) ( void*, uint64_t, uint32_t ) > ( vulkan_call ( vk::call::reset_pool ) ) ( vulkan_now.device, vulkan_now.pool, 0 );
	allocate.pool = vulkan_now.pool;
	allocate.count = 1;
	allocate.layouts = &kernel->set_layout;

	if ( reinterpret_cast < int32_t ( * ) ( void*, const vk::set_allocate*, uint64_t* ) > ( vulkan_call ( vk::call::allocate_sets ) ) ( vulkan_now.device, &allocate, &set ) != 0 )
		return false;

	int32_t count = kernel->reads + 2;

	for ( int32_t i = 0; i < count; i++ ) {
		const vulkan_buffer* which = i == 0 ? constants : i == count - 1 ? target : i - 1 < read_count ? reads [ i - 1 ] : target;

		ranges [ i ].buffer = which->buffer;
		writes [ i ].set = set;
		writes [ i ].binding = static_cast < uint32_t > ( i );
		writes [ i ].kind = i == 0 ? vk::uniform_buffer : vk::storage_buffer;
		writes [ i ].buffers = &ranges [ i ];
	}

	reinterpret_cast < void ( * ) ( void*, uint32_t, const vk::set_write*, uint32_t, const void* ) > ( vulkan_call ( vk::call::update_sets ) ) ( vulkan_now.device, static_cast < uint32_t > ( count ), writes, 0, nullptr );

	if ( !vulkan_begin ( ) )
		return false;

	reinterpret_cast < void ( * ) ( void*, uint32_t, uint64_t ) > ( vulkan_call ( vk::call::bind_pipeline ) ) ( vulkan_now.commands, vk::compute_bind, kernel->pipeline );
	reinterpret_cast < void ( * ) ( void*, uint32_t, uint64_t, uint32_t, uint32_t, const uint64_t*, uint32_t, const uint32_t* ) > ( vulkan_call ( vk::call::bind_sets ) ) ( vulkan_now.commands, vk::compute_bind, kernel->layout, 0, 1, &set, 0, nullptr );
	reinterpret_cast < void ( * ) ( void*, uint32_t, uint32_t, uint32_t ) > ( vulkan_call ( vk::call::dispatch ) ) ( vulkan_now.commands, static_cast < uint32_t > ( groups ), 1, 1 );

	return vulkan_finish ( );
}

bool host::vulkan_copy ( vulkan_buffer* to, const vulkan_buffer* from ) {
	vk::copy_region region;

	if ( !to || !from || to->bytes != from->bytes || !vulkan_begin ( ) )
		return false;

	region.size = static_cast < uint64_t > ( from->bytes );
	reinterpret_cast < void ( * ) ( void*, uint64_t, uint64_t, uint32_t, const vk::copy_region* ) > ( vulkan_call ( vk::call::copy_buffer ) ) ( vulkan_now.commands, from->buffer, to->buffer, 1, &region );

	return vulkan_finish ( );
}

#endif