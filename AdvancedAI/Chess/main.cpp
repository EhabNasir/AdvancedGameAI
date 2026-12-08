#include "GameScreen_Chess.h"

namespace
{
	struct game_loop final
	{
		bool on_ready(app::context & context)
		{
			_game_screen = std::make_unique<GameScreen_Chess>(context);

			return true;
		}

		void on_event(app::context const & context, SDL_Event const & event)
		{
			_game_screen->OnInputEvent(context, event);
		}

		void on_update(app::context const& context, float const& delta_time)
		{
			_game_screen->Update(context, delta_time);
		}

		void on_render(app::context & context)
		{
			app::render_pass pass = context.render(colors::grayscale(0.f));

			_game_screen->Render(context, pass);
		}

		private:
		std::unique_ptr<GameScreen_Chess> _game_screen;
	};
}

int APIENTRY WinMain(_In_ HINSTANCE hInst, _In_opt_ HINSTANCE hInstPrev, _In_ PSTR cmdline, _In_ int cmdshow)
{
	return app::init<game_loop>(
	{
		.title = "Chess",
		.width = kChessScreenWidth,
		.height = kChessScreenHeight,
		.flags = {app::launch_cursor},
	});
}
