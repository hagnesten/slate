#pragma once

#include "base/types/types.h"

#if defined ( __linux__ )

extern "C" {
	void* dlopen ( const char* name, int32_t flags );
	void* dlsym ( void* library, const char* name );
}

namespace vk {
	constexpr uint32_t application_info = 0;
	constexpr uint32_t instance_info = 1;
	constexpr uint32_t queue_info = 2;
	constexpr uint32_t device_info = 3;
	constexpr uint32_t submit_info = 4;
	constexpr uint32_t memory_info = 5;
	constexpr uint32_t fence_info = 8;
	constexpr uint32_t buffer_info = 12;
	constexpr uint32_t module_info = 16;
	constexpr uint32_t stage_info = 18;
	constexpr uint32_t compute_info = 29;
	constexpr uint32_t pipeline_layout_info = 30;
	constexpr uint32_t set_layout_info = 32;
	constexpr uint32_t pool_info = 33;
	constexpr uint32_t set_info = 34;
	constexpr uint32_t write_set = 35;
	constexpr uint32_t command_pool_info = 39;
	constexpr uint32_t command_info = 40;
	constexpr uint32_t begin_info = 42;

	constexpr uint32_t uniform_buffer = 6;
	constexpr uint32_t storage_buffer = 7;
	constexpr uint32_t compute_stage = 0x20;
	constexpr uint32_t compute_bind = 1;
	constexpr uint32_t compute_queue = 2;
	constexpr uint32_t host_visible = 2;
	constexpr uint32_t host_coherent = 4;
	constexpr uint32_t device_cpu = 4;
	constexpr uint32_t device_discrete = 2;
	constexpr uint32_t usage_copy_from = 1;
	constexpr uint32_t usage_copy_to = 2;
	constexpr uint32_t usage_uniform = 0x10;
	constexpr uint32_t usage_storage = 0x20;
	constexpr uint32_t reset_buffers = 2;
	constexpr uint32_t one_time = 1;
	constexpr uint64_t whole = ~0ull;

	struct app {
		uint32_t type = application_info;
		const void* next = nullptr;
		const char* name = nullptr;
		uint32_t version = 0;
		const char* engine = nullptr;
		uint32_t engine_version = 0;
		uint32_t api = 0;
	};

	struct instance_create {
		uint32_t type = instance_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		const app* application = nullptr;
		uint32_t layer_count = 0;
		const char* const* layers = nullptr;
		uint32_t extension_count = 0;
		const char* const* extensions = nullptr;
	};

	struct queue_create {
		uint32_t type = queue_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t family = 0;
		uint32_t count = 0;
		const float* priorities = nullptr;
	};

	struct device_create {
		uint32_t type = device_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t queue_count = 0;
		const queue_create* queues = nullptr;
		uint32_t layer_count = 0;
		const char* const* layers = nullptr;
		uint32_t extension_count = 0;
		const char* const* extensions = nullptr;
		const void* features = nullptr;
	};

	struct family {
		uint32_t flags;
		uint32_t count;
		uint32_t timestamp_bits;
		uint32_t granularity [ 3 ];
	};

	struct memory_type {
		uint32_t flags;
		uint32_t heap;
	};

	struct memory_heap {
		uint64_t size;
		uint32_t flags;
	};

	struct memory_properties {
		uint32_t type_count;
		memory_type types [ 32 ];
		uint32_t heap_count;
		memory_heap heaps [ 16 ];
	};

	struct buffer_create {
		uint32_t type = buffer_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint64_t size = 0;
		uint32_t usage = 0;
		uint32_t sharing = 0;
		uint32_t family_count = 0;
		const uint32_t* families = nullptr;
	};

	struct requirements {
		uint64_t size;
		uint64_t alignment;
		uint32_t bits;
	};

	struct memory_allocate {
		uint32_t type = memory_info;
		const void* next = nullptr;
		uint64_t size = 0;
		uint32_t index = 0;
	};

	struct module_create {
		uint32_t type = module_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		size_t size = 0;
		const uint32_t* code = nullptr;
	};

	struct set_binding {
		uint32_t binding = 0;
		uint32_t kind = 0;
		uint32_t count = 1;
		uint32_t stages = compute_stage;
		const void* samplers = nullptr;
	};

	struct set_layout_create {
		uint32_t type = set_layout_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t count = 0;
		const set_binding* bindings = nullptr;
	};

	struct pipeline_layout_create {
		uint32_t type = pipeline_layout_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t set_count = 0;
		const uint64_t* sets = nullptr;
		uint32_t range_count = 0;
		const void* ranges = nullptr;
	};

	struct stage_create {
		uint32_t type = stage_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t stage = compute_stage;
		uint64_t module = 0;
		const char* name = nullptr;
		const void* special = nullptr;
	};

	struct compute_create {
		uint32_t type = compute_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		stage_create stage;
		uint64_t layout = 0;
		uint64_t base = 0;
		int32_t base_index = -1;
	};

	struct pool_size {
		uint32_t kind;
		uint32_t count;
	};

	struct pool_create {
		uint32_t type = pool_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t max_sets = 0;
		uint32_t size_count = 0;
		const pool_size* sizes = nullptr;
	};

	struct set_allocate {
		uint32_t type = set_info;
		const void* next = nullptr;
		uint64_t pool = 0;
		uint32_t count = 0;
		const uint64_t* layouts = nullptr;
	};

	struct buffer_range {
		uint64_t buffer = 0;
		uint64_t offset = 0;
		uint64_t range = whole;
	};

	struct set_write {
		uint32_t type = write_set;
		const void* next = nullptr;
		uint64_t set = 0;
		uint32_t binding = 0;
		uint32_t element = 0;
		uint32_t count = 1;
		uint32_t kind = 0;
		const void* images = nullptr;
		const buffer_range* buffers = nullptr;
		const void* texels = nullptr;
	};

	struct command_pool_create {
		uint32_t type = command_pool_info;
		const void* next = nullptr;
		uint32_t flags = 0;
		uint32_t family = 0;
	};

	struct command_allocate {
		uint32_t type = command_info;
		const void* next = nullptr;
		uint64_t pool = 0;
		uint32_t level = 0;
		uint32_t count = 1;
	};

	struct command_begin {
		uint32_t type = begin_info;
		const void* next = nullptr;
		uint32_t flags = one_time;
		const void* inheritance = nullptr;
	};

	struct submit {
		uint32_t type = submit_info;
		const void* next = nullptr;
		uint32_t wait_count = 0;
		const uint64_t* waits = nullptr;
		const uint32_t* wait_stages = nullptr;
		uint32_t command_count = 0;
		void* const* commands = nullptr;
		uint32_t signal_count = 0;
		const uint64_t* signals = nullptr;
	};

	struct fence_create {
		uint32_t type = fence_info;
		const void* next = nullptr;
		uint32_t flags = 0;
	};

	struct copy_region {
		uint64_t from = 0;
		uint64_t to = 0;
		uint64_t size = 0;
	};

	enum class call : int32_t {
		create_instance, destroy_instance, enumerate_devices, device_properties, family_properties, memory_properties_of,
		create_device, destroy_device, get_queue, create_buffer, destroy_buffer, buffer_requirements, allocate_memory, free_memory,
		bind_memory, map_memory, unmap_memory, create_module, destroy_module, create_set_layout, destroy_set_layout,
		create_pipeline_layout, destroy_pipeline_layout, create_pipelines, destroy_pipeline, create_pool, destroy_pool, reset_pool,
		allocate_sets, update_sets, create_command_pool, destroy_command_pool, allocate_commands, begin_commands, end_commands,
		reset_commands, bind_pipeline, bind_sets, dispatch, copy_buffer, queue_submit, create_fence, destroy_fence, wait_fences,
		reset_fences, wait_idle, count
	};

	extern const char* const call_names [ static_cast < int32_t > ( call::count ) ];
}

namespace host {
	struct vulkan_buffer {
		uint32_t kind = 0x564b4255u;
		uint64_t buffer = 0;
		uint64_t memory = 0;
		void* mapped = nullptr;
		int32_t bytes = 0;
	};

	struct vulkan_kernel {
		uint32_t kind = 0x564b4b4eu;
		uint64_t module = 0;
		uint64_t set_layout = 0;
		uint64_t layout = 0;
		uint64_t pipeline = 0;
		int32_t reads = 0;
	};

	struct vulkan_state {
		void* library = nullptr;
		void* calls [ static_cast < int32_t > ( vk::call::count ) ] = { };
		void* instance = nullptr;
		void* physical = nullptr;
		void* device = nullptr;
		void* queue = nullptr;
		uint32_t family = 0;
		vk::memory_properties memory = { };
		uint64_t command_pool = 0;
		void* commands = nullptr;
		uint64_t fence = 0;
		uint64_t pool = 0;
		char name [ 256 ] = { };
	};

	extern vulkan_state vulkan_now;

	void* vulkan_call ( vk::call which );

	bool vulkan_open ( bool software );

	void vulkan_close ( );

	void vulkan_release ( void* object );

	void* vulkan_kernel_make ( const uint8_t* code, int32_t size );

	bool vulkan_buffer_make ( vulkan_buffer*& out, const void* data, int32_t bytes, uint32_t usage );

	bool vulkan_begin ( );

	bool vulkan_finish ( );

	bool vulkan_run ( vulkan_kernel* kernel, vulkan_buffer* constants, vulkan_buffer* const* reads, int32_t read_count, vulkan_buffer* target, int32_t groups );

	bool vulkan_copy ( vulkan_buffer* to, const vulkan_buffer* from );
}

#endif