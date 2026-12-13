#pragma once

#include "base/json/json.h"
#include "base/writer/writer.h"
#include "comp/property/property.h"

namespace actions {
	void drive_key ( comp::property& on, double time, float value, int32_t part );

	bool key_from_audio ( const base::json& args, base::json& result, base::writer& error );

	bool key_from_data ( const base::json& args, base::json& result, base::writer& error );

	bool audio_duck ( const base::json& args, base::json& result, base::writer& error );

	void drive_actions_add ( );
}