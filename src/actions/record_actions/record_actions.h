#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"
#include "host/screen/screen.h"
#include "media/images/png/png.h"

namespace actions {
	void record_shrink ( const host::screen_shot& from, int32_t width, int32_t height, media::picture& out );

	bool screen_record ( const base::json& args, base::json& result, base::writer& error );

	void record_actions_add ( );
}