#pragma once

#include "comp/project/project.h"
#include "media/images/gif/gif.h"
#include "media/video/mov/mov.h"
#include "media/video/avc_encode/avc_encoder/avc_encoder.h"
#include "media/video/mkv/mkv.h"
#include "media/video/mxf/mxf.h"
#include "media/sound/clip/clip.h"

namespace output {
	enum class job_state : int32_t {
		WAITING,
		RENDERING,
		DONE,
		FAILED,
		CANCELED,
		PAUSED
	};

	struct job {
		uint64_t id = 0;
		uint64_t source = 0;
		base::text name;
		base::text path;
		base::text format;
		double from = 0.0;
		double to = 0.0;
		int32_t scale = 100;
		int32_t width = 0;
		int32_t height = 0;
		double rate = 0.0;
		int32_t fit = 0;
		int32_t quality = 90;
		bool progressive = false;
		int32_t space = 0;
		job_state state = job_state::WAITING;
		int32_t done = 0;
		int32_t total = 0;
		base::text note;
		media::gif_writer film;
		media::avi_writer movie;
		media::mov_writer reel;
		media::avc_encoder coder;
		media::mkv_writer bundle;
		media::mxf_writer package;
		base::text codec;
		int32_t part = -1;
		int32_t parts = 0;
		uint64_t paused_stamp = 0;
		int32_t first = 0;
		int32_t span = 0;
		base::list < uint8_t > units;
	};

	struct queue_side {
		job* which = nullptr;
		media::picture image;
		media::sound mixed;
		bool loud = false;
		bool running = false;
	};

	struct queue_state {
		base::list < job > jobs;
		uint64_t next_id = 1;
		draw::canvas frame;
		media::picture image;
		media::sound mixed;
		queue_side side;
	};

	extern queue_state queue_now;

	constexpr int32_t job_state_count = 6;

	extern const char* const job_state_names [ job_state_count ];

	void frame_path ( const char* pattern, int32_t number, base::writer& out );

	int32_t queue_prores ( const char* codec );

	job& queue_add ( const comp::composition& from, const char* path, const char* format, double start, double end, int32_t scale, int32_t width = 0, int32_t height = 0, double rate = 0.0, int32_t fit = 0 );

	double queue_rate ( const job& which, const comp::composition& source );

	void queue_shape ( const job& which, draw::canvas& frame );

	job* queue_find ( uint64_t id );

	void queue_write_units ( job& which, const base::list < media::avc_access >& units );

	bool queue_sequence ( const job& which );

	void queue_remove_output ( const job& which );

	void queue_halt ( job& which, job_state state, const char* note );

	void queue_fail ( job& which, const char* note );

	void queue_coded ( job& which, const media::picture& image, const media::sound& mixed, bool loud );

	void queue_side_work ( void* context, int32_t first, int32_t last );

	void queue_settle ( );

	bool queue_frame ( job& which );

	int32_t queue_start ( );

	int32_t queue_start_one ( int32_t index );

	bool queue_step ( int32_t frames );

	void queue_reset ( );
}