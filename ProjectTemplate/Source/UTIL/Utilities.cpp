#include "Utilities.h"
#include "../CCL.h"
namespace UTIL
{
	GW::MATH::GVECTORF GetRandomVelocityVector()
	{
		GW::MATH::GVECTORF vel = { float((rand() % 20) - 10), 0.0f, float((rand() % 20) - 10) };
		if (vel.x <= 0.0f && vel.x > -1.0f)
			vel.x = -1.0f;
		else if (vel.x >= 0.0f && vel.x < 1.0f)
			vel.x = 1.0f;

		if (vel.z <= 0.0f && vel.z > -1.0f)
			vel.z = -1.0f;
		else if (vel.z >= 0.0f && vel.z < 1.0f)
			vel.z = 1.0f;

		GW::MATH::GVector::NormalizeF(vel, vel);

		return vel;
	}

	//[*]
	//void ChangeCurrentMusic(entt::registry registry, char* filePath)
	void ChangeCurrentMusic(entt::registry& registry, char* filePath)
	{
		using namespace GW::AUDIO;
		GMusic& music = registry.ctx().get<GMusic>();
		GAudio& gameAudio = registry.ctx().get<GAudio>();
		music.Create(filePath, gameAudio);
		music.Play(true);
	}
} // namespace UTIL