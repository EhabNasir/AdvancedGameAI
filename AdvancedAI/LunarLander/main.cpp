#include "GameScreen_Lunar.h"

namespace
{
	struct game_loop final
	{
		bool on_ready(app::context & context)
		{
			_game_screen = std::make_unique<GameScreen_Lunar>(context);

			return true;
		}

		void on_update(app::context const & context, float const & delta_time)
		{
			_game_screen->Update(context, delta_time);
		}

		void on_render(app::context & context)
		{
			app::render_pass pass = context.render(colors::blue);

			_game_screen->Render(pass);
		}

		private:
		std::unique_ptr<GameScreen_Lunar> _game_screen;
	};
}

int APIENTRY WinMain(_In_ HINSTANCE hInst, _In_opt_ HINSTANCE hInstPrev, _In_ PSTR cmdline, _In_ int cmdshow)
{
	return app::init<game_loop>(
	{
		.title = "Lunar Lander",
		.width = kLunarScreenWidth,
		.height = kLunarScreenHeight,
		.flags = {app::launch_cursor},
	});
}
