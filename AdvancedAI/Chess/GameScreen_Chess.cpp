//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#include "GameScreen_Chess.h"
#include "SDLGame/numeric.h"
#include "SDLGame/app.h"
#include <iostream>
#include "ChessConstants.h"
#include "ChessMoveHistory.h"
#include "ChessPlayerAI.h"
#include "FENStringLoader.h"

using namespace::std;

//--------------------------------------------------------------------------------------------------
//          Board structure
// |-------------------------------|
// |0,0|1,0|2,0|3,0|4,0|5,0|6,0|7,0|
// |-------------------------------|
// |0,1|1,1|2,1|3,1|4,1|5,1|6,1|7,1|
// |-------------------------------|
// |0,2|1,2|2,2|3,2|4,2|5,2|6,2|7,2|
// |-------------------------------|
// |0,3|1,3|2,3|3,3|4,3|5,3|6,3|7,3|
// |-------------------------------|
// |0,4|1,4|2,4|3,4|4,4|5,4|6,4|7,4|
// |-------------------------------|
// |0,5|1,5|2,5|3,5|4,5|5,5|6,5|7,5|
// |-------------------------------|
// |0,6|1,6|2,6|3,6|4,6|5,6|6,6|7,6|
// |-------------------------------|
// |0,7|1,7|2,7|3,7|4,7|5,7|6,7|7,7|
// |-------------------------------|
//--------------------------------------------------------------------------------------------------

GameScreen_Chess::GameScreen_Chess(app::context & context)
{
	//Set up board.
	mBackgroundTexture	= context.load_image(kChessBoardPath, SDL_SCALEMODE_NEAREST);

	mChessBoard			= new Board();
	mPlayerTurn = FEN::LoadFEN(*mChessBoard, FENStartPositions);

	//Load in the spritesheets.
	mWhitePiecesSpritesheet = context.load_image(kChessWhitePiecesPath, SDL_SCALEMODE_NEAREST);
	mBlackPiecesSpritesheet = context.load_image(kChessBlackPiecesPath, SDL_SCALEMODE_NEAREST);
	mSelectedPieceSpritesheet = context.load_image(kSelectedChessPiecePath, SDL_SCALEMODE_NEAREST);
	mSquareHighlightSpritesheet = context.load_image(kChessSquareRedHighlightPath, SDL_SCALEMODE_NEAREST);
	mPreviousMoveHighlightSpritesheet = context.load_image(kChessSquareBlueHighlightPath, SDL_SCALEMODE_NEAREST);
	mGameStateSpritesheet = context.load_image(kChessGameStatesPath, SDL_SCALEMODE_NEAREST);

	//Start values.
	mLastMove				= new Move(SDL_Point(999,999), SDL_Point(999,999));
	mSelectedPiecePosition  = SDL_Point();
	mPlayers[COLOUR_WHITE]	= new ChessPlayer(context, COLOUR_WHITE, &mHighlightPositions, &mSelectedPiecePosition); //HUMAN PLAYER
	mPlayers[COLOUR_BLACK]	= new ChessPlayerAI(context, COLOUR_BLACK, &mHighlightPositions, &mSelectedPiecePosition); //AI PLAYER
	mAIPlayerPlaying		= true;
	mTurnState				= TURNSTATE_PRE;
	mHighlightsOn			= false;
	mGameState				= GAMESTATE_NORMAL;
	mPreTurnTextTimer		= 0;
	mLastClickedLocation	= SDL_Point({ 9,9 }); //Ignored on first run
}

//--------------------------------------------------------------------------------------------------

GameScreen_Chess::~GameScreen_Chess()
{
	delete mPlayers[COLOUR_WHITE];
	delete mPlayers[COLOUR_BLACK];

	delete mLastMove;
	mLastMove = NULL;
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Chess::Render(app::context & context, app::render_pass & pass)
{
	RenderBoard(pass);
	RenderPreTurnText(pass);

	if(mPlayers[mPlayerTurn]->GetTurnPhase() == PAWN_PROMOTION)
		mPlayers[mPlayerTurn]->RenderPawnPromotion(context, pass);
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Chess::Update(app::context const& context, float const& delta_time)
{
	//Game progression.
	switch(mTurnState)
	{
		case TURNSTATE_PRE:
			//Lets find out what state the player finds itself in.
			mGameState			= mPlayers[mPlayerTurn]->PreTurn(mChessBoard);
			mTurnState			= TURNSTATE_PLAY;
			mPreTurnTextTimer	= kPreTurnTextTime;

			//Output via MoveHistory.
			MoveHistory::Instance()->OutputGameState(mGameState, mPlayerTurn);
		break;

		case TURNSTATE_PLAY:
			if(mGameState == GAMESTATE_NORMAL || mGameState == GAMESTATE_CHECK)
			{
				//Tick down the time the text is on screen.
				mPreTurnTextTimer -= delta_time;

				//Take the turn, and when it returns true a turn has been taken.
				if(mPlayers[mPlayerTurn]->TakeATurn(mLastClickedLocation, mChessBoard))
					mTurnState = TURNSTATE_POST;
			}
			else if(mGameState == GAMESTATE_CHECKMATE)
			{
				//Optionally handle quitting/restarting if desired
			}
			else if(mGameState == GAMESTATE_STALEMATE)
			{
				//Optionally handle quitting if desired
			}
		break;

		case TURNSTATE_POST:
			//Let the player clean up after itself.
			mPlayers[mPlayerTurn]->EndTurn(mChessBoard);

			//Change players.
			mPlayerTurn = mPlayerTurn == COLOUR_WHITE ? COLOUR_BLACK : COLOUR_WHITE;

			mTurnState = TURNSTATE_PRE;
		break;
	}
}

void GameScreen_Chess::OnInputEvent(app::context const& context, SDL_Event const& event)
{
	//Additional input unrelated to player.
	switch (event.type)
	{
		//Deal with mouse click input.
	case SDL_EVENT_KEY_UP:
		switch (event.key.key)
		{
		case SDLK_H:
			mHighlightsOn = !mHighlightsOn;
			break;
		}
		break;

	default:
		break;
	}

	switch (event.type)
	{
		//Deal with mouse click input.
	case SDL_EVENT_MOUSE_BUTTON_UP:
		switch (event.button.button)
		{
		case SDL_BUTTON_LEFT:
			mLastClickedLocation = SDL_Point({ static_cast<int>(event.button.x / kChessPieceDimensions), static_cast<int>(event.button.y / kChessPieceDimensions) });
			break;

		default:
			break;
		}
		break;
	}
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Chess::RenderBoard(app::render_pass & pass)
{
	//Draw the black and white board.
	pass.render_sprite(mBackgroundTexture, numeric::point(0, 0), {});

	//Draw each piece.
	for(int x = 0; x < kBoardDimensions; x++)
	{
		for(int y = 0; y < kBoardDimensions; y++)
		{
			BoardPiece piece = mChessBoard->currentLayout[x][y];
			RenderPiece(pass, piece, SDL_Point(x*kChessPieceDimensions, y*kChessPieceDimensions));
		}
	}

	//Draw the highlight over the selected piece.
	if(mSelectedPiecePosition.x != -1 && mSelectedPiecePosition.y != -1)
	{
		SDL_Rect destRect = {mSelectedPiecePosition.x*kChessPieceDimensions, mSelectedPiecePosition.y*kChessPieceDimensions, kChessPieceDimensions, kChessPieceDimensions};
		SDL_FRect portionOfSpritesheet = {0, 0, kChessPieceDimensions, kChessPieceDimensions};
		portionOfSpritesheet.y = static_cast<float>(mChessBoard->currentLayout[mSelectedPiecePosition.x][mSelectedPiecePosition.y].piece * kChessPieceDimensions);

		pass.render_atlas(mSelectedPieceSpritesheet, numeric::point(destRect.x, destRect.y),
		{
			.region = portionOfSpritesheet,
		});
	}

	//Draw highlights.
	RenderHighlights(pass);
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Chess::RenderPiece(app::render_pass & pass, BoardPiece boardPiece, SDL_Point position)
{
	app::texture spritesheet;
	switch(boardPiece.colour)
	{
		case COLOUR_WHITE:
			spritesheet = mWhitePiecesSpritesheet;
		break;

		case COLOUR_BLACK:
			spritesheet = mBlackPiecesSpritesheet;
		break;

		case COLOUR_NONE:
			return;
		break;

		default:
			return;
		break;
	};

	SDL_FRect portionOfSpritesheet = {0, 0, kChessPieceDimensions, kChessPieceDimensions};
	portionOfSpritesheet.y = static_cast<float>(boardPiece.piece * kChessPieceDimensions);

	pass.render_atlas(spritesheet, numeric::point(position.x, position.y),
	{
		.region = portionOfSpritesheet,
	});

}

//--------------------------------------------------------------------------------------------------

void GameScreen_Chess::RenderHighlights(app::render_pass & pass)
{
	//Always highlight previous move, if there is one.
	if(MoveHistory::Instance()->HasRecordedMoves())
	{
		Move lastMove = MoveHistory::Instance()->GetLastMove();

		SDL_Rect destRectStart = {lastMove.from_X*kChessPieceDimensions, lastMove.from_Y*kChessPieceDimensions, kChessPieceDimensions, kChessPieceDimensions};
		SDL_Rect destRectEnd   = {lastMove.to_X*kChessPieceDimensions, lastMove.to_Y*kChessPieceDimensions, kChessPieceDimensions, kChessPieceDimensions};
		SDL_FRect portionOfSpritesheet = {0, 0, kChessPieceDimensions, kChessPieceDimensions};

		pass.render_atlas(mPreviousMoveHighlightSpritesheet, numeric::point(destRectStart.x, destRectStart.y), {.region = portionOfSpritesheet});
		pass.render_atlas(mPreviousMoveHighlightSpritesheet, numeric::point(destRectEnd.x, destRectEnd.y), {.region = portionOfSpritesheet});
	}

	if( mHighlightsOn )
	{
		if( mPlayers[mPlayerTurn]->GetTurnPhase() == SELECT_A_POSITION )
		{
			for( unsigned int i = 0; i < mHighlightPositions.size(); i++ )
			{
				SDL_Rect destRect = {mHighlightPositions[i].x*kChessPieceDimensions, mHighlightPositions[i].y*kChessPieceDimensions, kChessPieceDimensions, kChessPieceDimensions};
				SDL_FRect portionOfSpritesheet = {0, 0, kChessPieceDimensions, kChessPieceDimensions};

				pass.render_atlas(mSquareHighlightSpritesheet, numeric::point(destRect.x, destRect.y),
				{
					.region = portionOfSpritesheet,
				});
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Chess::RenderPreTurnText(app::render_pass & pass)
{
	if(mPreTurnTextTimer > 0.0f)
	{
		//Render text.
		SDL_Rect destRect = {(int)(kChessScreenWidth*0.2f), (int)(kChessScreenHeight*0.25f), kPreTurnTextWidth, kPreTurnTextHeight};
		SDL_FRect portionOfSpritesheet = {0, static_cast<float>(mGameState*kPreTurnTextHeight), kPreTurnTextWidth, kPreTurnTextHeight};

		//If AI turn, lets modify the text to inform the human player why the game seems to have frozen.
		//AI is always BLACK at the moment.
		if(mAIPlayerPlaying && mPlayerTurn == COLOUR_BLACK && mGameState == GAMESTATE_NORMAL)
			portionOfSpritesheet.y = kPreTurnTextHeight;

		pass.render_atlas(mGameStateSpritesheet, numeric::point(destRect.x, destRect.y),
		{
			.region = portionOfSpritesheet,
		});

		//Render last move in highlighted squares.
		SDL_FRect portionOfHighlightSpritesheet = {0, 0, kChessPieceDimensions, kChessPieceDimensions};

		SDL_Rect destRect_FromPosition = {mLastMove->from_X*kChessPieceDimensions, mLastMove->from_Y*kChessPieceDimensions, kChessPieceDimensions, kChessPieceDimensions};

		pass.render_atlas(mSquareHighlightSpritesheet, numeric::point(destRect_FromPosition.x, destRect_FromPosition.y),
		{
			.region = portionOfHighlightSpritesheet,
		});

		SDL_Rect destRect_ToPosition = {mLastMove->to_X*kChessPieceDimensions, mLastMove->to_Y*kChessPieceDimensions, kChessPieceDimensions, kChessPieceDimensions};

		pass.render_atlas(mSquareHighlightSpritesheet, numeric::point(destRect_ToPosition.x, destRect_ToPosition.y),
		{
			.region = portionOfHighlightSpritesheet,
		});
	}
}

//--------------------------------------------------------------------------------------------------