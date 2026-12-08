//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#include "ChessPlayer.h"
#include "SDLGame/numeric.h"
#include <iostream>
#include "ChessConstants.h"
#include "ChessMoveHistory.h"

using namespace::std;

//--------------------------------------------------------------------------------------------------

ChessPlayer::ChessPlayer(app::context & context, COLOUR colour, vector<SDL_Point>* highlights, SDL_Point* selectedPiecePosition)
{
	//Spritesheet for drawing the pawn promotion popup.
	mSelectAPieceTexture = context.load_image(kChessSelectAPiecePath);
	mPawnPromotionDrawPosition.x = kChessScreenWidth / 4;
	mPawnPromotionDrawPosition.y = kChessScreenHeight / 4;
	mPawnPromotionDrawPosition.w = static_cast<int>(app::get_texture_size(mSelectAPieceTexture).first);
	mPawnPromotionDrawPosition.h = static_cast<int>(app::get_texture_size(mSelectAPieceTexture).second * 0.5f);

	//Start values.
	mTeamColour = colour;
	mHighlightPositions = highlights;
	mTurnPhase = SELECT_A_PIECE;
	mSelectedPiecePosition = selectedPiecePosition;
	mInCheck = false;
}

ChessPlayer::~ChessPlayer()
{
	mHighlightPositions = NULL;
	mSelectedPiecePosition = NULL;
}

//--------------------------------------------------------------------------------------------------

GAMESTATE ChessPlayer::PreTurn(Board* currentBoard)
{
	//Check whether this player is in CHECK, CHECKMATE or STALEMATE.
	mInCheck = CheckForCheck( *currentBoard, mTeamColour );

	//Remove any highlight position as we have yet to select a piece.
	mSelectedPiecePosition->x = -1;
	mSelectedPiecePosition->y = -1;

	//If we are in CHECK, can we actually make a move to get us out of it?
	if( mInCheck )
	{
		if(CheckForCheckmate( *currentBoard, mTeamColour ))
			return GAMESTATE_CHECKMATE;
		else
			return GAMESTATE_CHECK;
	}
	else
	{
		if(CheckForStalemate( *currentBoard, mTeamColour ))
			return GAMESTATE_STALEMATE;
		else
			return GAMESTATE_NORMAL;
	}

	//Return normal if none of the above conditions have been met.
	return GAMESTATE_NORMAL;
}

//--------------------------------------------------------------------------------------------------

bool ChessPlayer::MakeAMove(SDL_Point boardPosition, Board* currentBoard, bool recordMove)
{
	//Ensure the position passed in is within the board dimensions.
	if( boardPosition.x<= kBoardDimensions && boardPosition.y <= kBoardDimensions )
	{
		if( mTurnPhase == SELECT_A_PIECE )
		{
			//If the piece selected is of the same colour as the current player - Deal with it.
			if(currentBoard->currentLayout[boardPosition.x][boardPosition.y].colour == mTeamColour )
			{
				//Valid position so store it and get possible moves.
				*mSelectedPiecePosition = boardPosition;
				BoardPiece boardPiece = currentBoard->currentLayout[boardPosition.x][boardPosition.y];

				//Clear all highlighted moves before repopulating in GetMoveOptions() function.
				if(boardPiece.colour == mTeamColour)
					mHighlightPositions->clear();


				vector<Move> moves;
				GetPieceMoveOptions(*mSelectedPiecePosition, boardPiece, *currentBoard, moves);

				//Is this a valid move?
				for(unsigned int i = 0; i < moves.size(); i++)
				{
					Board boardToTest = *currentBoard;
					boardToTest.currentLayout[moves[i].to_X][moves[i].to_Y] = boardToTest.currentLayout[moves[i].from_X][moves[i].from_Y];
					boardToTest.currentLayout[moves[i].from_X][moves[i].from_Y] = BoardPiece();

					if(!CheckForCheck(boardToTest, mTeamColour))
						mHighlightPositions->push_back(SDL_Point(moves[i].to_X, moves[i].to_Y));
				}

				//Change move type.
				mTurnPhase = SELECT_A_POSITION;
			}
			else
			{
				//TODO: Play a negative sound.
			}
		}
		else if( mTurnPhase == SELECT_A_POSITION )
		{
			//Check if this position is actually another piece of the current players colour.
			//If so, switch the turn type and recall this function.
			if(currentBoard->currentLayout[boardPosition.x][boardPosition.y].colour == mTeamColour )
			{
				mTurnPhase = SELECT_A_PIECE;
				MakeAMove(boardPosition, currentBoard, true);
			}
			else
			{
				bool validPosition = false;

				//Check if this is a position within the highlighted options.
				for( unsigned int i = 0; i < mHighlightPositions->size(); i++ )
				{
					SDL_Point highlightPos = mHighlightPositions->at(i);
					if ((boardPosition.x) == highlightPos.x && (boardPosition.y) == highlightPos.y)
					{
						validPosition = true;
						break;
					}
				}

				//If we selected a valid position from the highlighted options, then move the piece.
				if( validPosition == true )
				{
					//If this was an en'passant move the taken piece will not be in the square we moved to.
					if(currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y].piece == PIECE_PAWN )
					{
						//If the pawn is on its start position and it double jumps, then en'passant may be available for opponent.
						if( (mSelectedPiecePosition->y == 1 && boardPosition.y == 3) ||
							(mSelectedPiecePosition->y == 6 && boardPosition.y == 4) )
						{
							currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y].canEnPassant = true;
						}
					}

					//En'Passant removal of enemy pawn.
					//If our pawn moved into an empty position to the left or right, then must be En'Passant.
					if ( mSelectedPiecePosition->x != boardPosition.x &&
						currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y].piece == PIECE_PAWN &&
						currentBoard->currentLayout[boardPosition.x][boardPosition.y].piece == PIECE_NONE)
					{
						//New COLUMN old ROW
						currentBoard->currentLayout[boardPosition.x][mSelectedPiecePosition->y] = BoardPiece();
					}

					//CASTLING - Move the rook.
					if(currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y].piece == PIECE_KING )
					{
						//Are we moving 2 spaces??? This indicates CASTLING.
						if( boardPosition.x-mSelectedPiecePosition->x == 2 )
						{
							//Moving 2 spaces to the right - Move the ROOK on the right into its new position.
							currentBoard->currentLayout[mSelectedPiecePosition->x+3][mSelectedPiecePosition->y].hasMoved = true;
							currentBoard->currentLayout[mSelectedPiecePosition->x+1][mSelectedPiecePosition->y] = currentBoard->currentLayout[mSelectedPiecePosition->x+3][mSelectedPiecePosition->y];
							currentBoard->currentLayout[mSelectedPiecePosition->x+3][mSelectedPiecePosition->y] = BoardPiece();
						}
						else if( boardPosition.x-mSelectedPiecePosition->x == -2 )
						{
							//Moving 2 spaces to the left - Move the ROOK on the left into its new position.
							//Move the piece into new position.
							currentBoard->currentLayout[mSelectedPiecePosition->x-4][mSelectedPiecePosition->y].hasMoved = true;
							currentBoard->currentLayout[mSelectedPiecePosition->x-1][mSelectedPiecePosition->y] = currentBoard->currentLayout[mSelectedPiecePosition->x-4][mSelectedPiecePosition->y];
							currentBoard->currentLayout[mSelectedPiecePosition->x-4][mSelectedPiecePosition->y] = BoardPiece();
						}
					}

					Move move = Move(*mSelectedPiecePosition, boardPosition);

					COLOUR colPieceMoving = currentBoard->currentLayout[move.from_X][move.from_Y].colour;
					PIECE pieceMoving = currentBoard->currentLayout[move.from_X][move.from_Y].piece;
					COLOUR colPieceMoveTo = currentBoard->currentLayout[move.to_X][move.to_X].colour;

					if (pieceMoving == PIECE_PAWN) move.type |= MOVE_PAWN;
					if (colPieceMoveTo != COLOUR_NONE && colPieceMoveTo != colPieceMoving) move.type |= TAKE_PIECE;

					if ((move.type & (MOVE_PAWN | TAKE_PIECE)) > 0)
					{
						currentBoard->stalemateCounter = 0;
					}
					else
					{
						currentBoard->stalemateCounter++;
					}

					//Move the piece into new position.
					currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y].hasMoved = true;
					currentBoard->currentLayout[boardPosition.x][boardPosition.y] = currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y];
					currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y] = BoardPiece();

					if (recordMove) MoveHistory::Instance()->StoreMove(move);

					//Piece is in a new position.
					mSelectedPiecePosition->x = boardPosition.x;
					mSelectedPiecePosition->y = boardPosition.y;

					//Check if we need to promote a pawn.
					if(currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y].piece == PIECE_PAWN &&
						(mSelectedPiecePosition->y == 0 || mSelectedPiecePosition->y == 7) )
					{
						//Time to promote.
						mTurnPhase = PAWN_PROMOTION;
					}
					else
					{
						//Turn finished.
						return true;
					}
				}
			}
		}
		else if( mTurnPhase == PAWN_PROMOTION )
		{
			//Convert board position from board coordinates back into screen coordinates, assume they clicked the centre of the piece
			SDL_Point screenCoords =
			{
				.x = (boardPosition.x * kChessPieceDimensions) + kChessPieceDimensions / 2,
				.y = (boardPosition.y * kChessPieceDimensions) + kChessPieceDimensions / 2,
			};

			if( screenCoords.x > mPawnPromotionDrawPosition.x &&
				screenCoords.x < mPawnPromotionDrawPosition.x + mPawnPromotionDrawPosition.w &&
				screenCoords.y > mPawnPromotionDrawPosition.y &&
				screenCoords.y < mPawnPromotionDrawPosition.y + mPawnPromotionDrawPosition.h )
			{
				double relativeXPosition = boardPosition.x - mPawnPromotionDrawPosition.x;

				//Convert original board click to piece
				PIECE newPieceType  = (PIECE)(boardPosition.x -1);

				//Change the PAWN into the selected piece.
				currentBoard->currentLayout[mSelectedPiecePosition->x][mSelectedPiecePosition->y].piece = newPieceType;

				//Turn finished.
				return true;
			}
		}
	}

	//Not finished turn yet.
	return false;
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::GetNumberOfLivingPieces(Board* currentBoard)
{
	mNumberOfLivingPieces = 0;

	for(int x = 0; x < kBoardDimensions; x++)
	{
		for(int y = 0; y < kBoardDimensions; y++)
		{
			//Check for pieces.
			BoardPiece currentPiece = currentBoard->currentLayout[x][y];
			if(currentPiece.colour == mTeamColour && currentPiece.piece != PIECE_NONE)
				mNumberOfLivingPieces++;
		}
	}
}

//--------------------------------------------------------------------------------------------------

std::vector<Move> ChessPlayer::GetAllMoveOptions(Board boardToTest, COLOUR teamColour)
{
	int numberOfPiecesFound = 0;

	//Remove any previously stored move options.
	std::vector<Move> moves;

	//Go through the board and get the moves for all pieces of our colour.
	for(int x = 0; x < kBoardDimensions; x++)
	{
		for (int y = 0; y < kBoardDimensions; y++)
		{
			//Check for pieces.
			BoardPiece currentPiece = boardToTest.currentLayout[x][y];
			if (currentPiece.piece == PIECE_NONE || currentPiece.colour != teamColour)
				continue;
				
			numberOfPiecesFound++;

			//All pieces move differently.
			SDL_Point piecePosition = SDL_Point(x, y);

			switch (currentPiece.piece)
			{
			case PIECE_PAWN:
				GetPawnMoveOptions(piecePosition, currentPiece, boardToTest, moves);
				break;

			case PIECE_KNIGHT:
				GetKnightMoveOptions(piecePosition, currentPiece, boardToTest, moves);
				break;

			case PIECE_BISHOP:
				GetDiagonalMoveOptions(piecePosition, currentPiece, boardToTest, moves);
				break;

			case PIECE_ROOK:
				GetHorizontalAndVerticalMoveOptions(piecePosition, currentPiece, boardToTest, moves);
				break;

			case PIECE_QUEEN:
				GetHorizontalAndVerticalMoveOptions(piecePosition, currentPiece, boardToTest, moves);
				GetDiagonalMoveOptions(piecePosition, currentPiece, boardToTest, moves);
				break;

			case PIECE_KING:
				GetKingMoveOptions(piecePosition, currentPiece, boardToTest, moves);
				break;

			case PIECE_NONE:
				break;

			default:
				break;
			}

			//Early exit - No point searching when we have already found all our pieces.
			if (numberOfPiecesFound == mNumberOfLivingPieces)
				return moves;
		}
	}
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::GetPieceMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves)
{
	//All pieces move differently.
	switch(boardPiece.piece)
	{
		case PIECE_PAWN:
			GetPawnMoveOptions(piecePosition, boardPiece, boardToTest, moves);
		break;

		case PIECE_KNIGHT:
			GetKnightMoveOptions(piecePosition, boardPiece, boardToTest, moves);
		break;

		case PIECE_BISHOP:
			GetDiagonalMoveOptions(piecePosition, boardPiece, boardToTest, moves);
		break;

		case PIECE_ROOK:
			GetHorizontalAndVerticalMoveOptions(piecePosition, boardPiece, boardToTest, moves);
		break;

		case PIECE_QUEEN:
			GetHorizontalAndVerticalMoveOptions(piecePosition, boardPiece, boardToTest, moves);
			GetDiagonalMoveOptions(piecePosition, boardPiece, boardToTest, moves);
		break;

		case PIECE_KING:
			GetKingMoveOptions(piecePosition, boardPiece, boardToTest, moves);
		break;

		case PIECE_NONE:
		break;

		default:
		break;
	}
}

//--------------------------------------------------------------------------------------------------

bool ChessPlayer::CheckMoveOptionValidityAndStoreMove(Move moveToCheck, COLOUR pieceColour, Board boardToTest, vector<Move>& moves)
{
	if(moveToCheck.to_X >= 0 && moveToCheck.to_X < kBoardDimensions && moveToCheck.to_Y >= 0 && moveToCheck.to_Y < kBoardDimensions)
	{
		//We check with colour passed in to enable the same functions to construct attacked spaces
		//as well as constructing the positions we can move to.
		if (boardToTest.currentLayout[moveToCheck.to_X][moveToCheck.to_Y].piece == PIECE_NONE)
		{
			//Will this leave us in check?
			boardToTest.currentLayout[moveToCheck.to_X][moveToCheck.to_Y] = boardToTest.currentLayout[moveToCheck.from_X][moveToCheck.from_Y];
			boardToTest.currentLayout[moveToCheck.from_X][moveToCheck.from_Y] = BoardPiece();

			if (!CheckForCheck(boardToTest, pieceColour))
					moves.push_back(moveToCheck);
		}
		else
		{
			//A piece so no more moves after this, but can we take it?
			if (boardToTest.currentLayout[moveToCheck.to_X][moveToCheck.to_Y].colour != pieceColour)
			{
				//Will this leave us in check?
				boardToTest.currentLayout[moveToCheck.to_X][moveToCheck.to_Y] = boardToTest.currentLayout[moveToCheck.from_X][moveToCheck.from_Y];
				boardToTest.currentLayout[moveToCheck.from_X][moveToCheck.from_Y] = BoardPiece();

				if (!CheckForCheck(boardToTest, pieceColour))
				{
					moveToCheck.type |= TAKE_PIECE;
					moves.push_back(moveToCheck);
				}
			}

			//Hit a piece, so no more moves in this direction.
			return false;
		}

		return true;
	}

	return false;
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::ClearEnPassant(Board* currentBoard)
{
	for(int x = 0; x < kBoardDimensions; x++)
	{
		for(int y = 0; y < kBoardDimensions; y++)
		{
			//Clear opponents en'Passant, not ours. Ours needs to be available for the opponents turn.
			if(currentBoard->currentLayout[x][y].piece == PIECE_PAWN && currentBoard->currentLayout[x][y].colour != mTeamColour)
			{
				currentBoard->currentLayout[x][y].canEnPassant = false;
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::GetPawnMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves)
{
	Board tempBoard = boardToTest;
	int pawnDirection = boardPiece.colour == COLOUR_WHITE ? -1 : 1;

	//Single step FORWARD.

	int xPos = piecePosition.x;
	int yPos = piecePosition.y+pawnDirection;
	if (yPos >= 0 && yPos < kBoardDimensions && tempBoard.currentLayout[xPos][yPos].piece == PIECE_NONE)
	{
		//Will this leave us in check? Only interested in check if its one of our moves.
		tempBoard.currentLayout[xPos][yPos] = tempBoard.currentLayout[piecePosition.x][piecePosition.y];
		tempBoard.currentLayout[piecePosition.x][piecePosition.y] = BoardPiece();

		if (!CheckForCheck(tempBoard, boardPiece.colour))
		{
			if (piecePosition.y + pawnDirection == 0 || piecePosition.y + pawnDirection == 7)
			{
				moves.push_back(Move(piecePosition, SDL_Point(piecePosition.x, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE, PIECE_BISHOP));
				moves.push_back(Move(piecePosition, SDL_Point(piecePosition.x, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE, PIECE_KNIGHT));
				moves.push_back(Move(piecePosition, SDL_Point(piecePosition.x, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE, PIECE_ROOK));
				moves.push_back(Move(piecePosition, SDL_Point(piecePosition.x, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE, PIECE_QUEEN));
			}
			else
			{
				moves.push_back(Move(piecePosition, SDL_Point(piecePosition.x, piecePosition.y + pawnDirection), MOVE_PAWN));
			}
		}
	}

	//Double step FORWARD.
	if((piecePosition.y == 1 && boardPiece.colour == COLOUR_BLACK) || (piecePosition.y == 6 && boardPiece.colour == COLOUR_WHITE))
	{
		//Rest the board.
		tempBoard = boardToTest;

		int yPos2 = piecePosition.y+pawnDirection*2;
		if (tempBoard.currentLayout[xPos][yPos].piece == PIECE_NONE && tempBoard.currentLayout[xPos][yPos2].piece == PIECE_NONE)
		{
			//Will this leave us in check? Only interested in check if its one of our moves.
			tempBoard.currentLayout[xPos][yPos2] = tempBoard.currentLayout[piecePosition.x][piecePosition.y];
			tempBoard.currentLayout[piecePosition.x][piecePosition.y] = BoardPiece();

			if (!CheckForCheck(tempBoard, boardPiece.colour))
			{
				moves.push_back(Move(piecePosition, SDL_Point(piecePosition.x, yPos2), MOVE_PAWN));
			}
		}
	}

	//En'Passant move.
	if( (piecePosition.y == 3 && boardPiece.colour == COLOUR_WHITE) ||
		(piecePosition.y == 4 && boardPiece.colour == COLOUR_BLACK) )
	{
		//Test the board.
		tempBoard = boardToTest;

		//Pawn beside us, can we en'passant.
		if (piecePosition.x - 1 >= 0)
		{
			xPos = piecePosition.x - 1;
			yPos = piecePosition.y;
			BoardPiece leftPiece = tempBoard.currentLayout[xPos][yPos];
			if (leftPiece.piece == PIECE_PAWN && leftPiece.canEnPassant == true)
			{
				//Will this leave us in check? Only interested in check if its one of our moves.
				tempBoard.currentLayout[xPos][yPos] = tempBoard.currentLayout[piecePosition.x][piecePosition.y];
				tempBoard.currentLayout[piecePosition.x][piecePosition.y] = BoardPiece();

				if (!CheckForCheck(tempBoard, boardPiece.colour))
					moves.push_back(Move(piecePosition, SDL_Point(piecePosition.x - 1, piecePosition.y + pawnDirection), (MOVE_PAWN | TAKE_PIECE)));
			}
		}

		//Reset the board.
		tempBoard = boardToTest;

		if (piecePosition.x + 1 <= 7)
		{
			xPos = piecePosition.x + 1;
			BoardPiece leftPiece = tempBoard.currentLayout[xPos][yPos];

			if (tempBoard.currentLayout[xPos][yPos].piece == PIECE_PAWN && tempBoard.currentLayout[xPos][yPos].canEnPassant == true)
			{
				//Will this leave us in check? Only interested in check if its one of our moves.
				tempBoard.currentLayout[xPos][yPos] = tempBoard.currentLayout[piecePosition.x][piecePosition.y];
				tempBoard.currentLayout[piecePosition.x][piecePosition.y] = BoardPiece();

				if (!CheckForCheck(tempBoard, boardPiece.colour))
					moves.push_back(Move(piecePosition, SDL_Point(piecePosition.x + 1, piecePosition.y + pawnDirection), (MOVE_PAWN | TAKE_PIECE)));
			}
		}
	}

	//Take a piece move.
	if(piecePosition.y > 0 && piecePosition.y < kBoardDimensions-1)
	{
		//Ahead of selected pawn to the LEFT.
		if(piecePosition.x > 0)
		{
			//Rest the board.
			tempBoard = boardToTest;

			int xPos = piecePosition.x-1;
			int yPos = piecePosition.y+pawnDirection;
			BoardPiece aheadLeftPiece = tempBoard.currentLayout[xPos][yPos];
			if (aheadLeftPiece.piece != PIECE_NONE && aheadLeftPiece.colour != boardPiece.colour)
			{
				//Will this leave us in check? Only interested in check if its one of our moves.
				tempBoard.currentLayout[xPos][yPos] = tempBoard.currentLayout[piecePosition.x][piecePosition.y];
				tempBoard.currentLayout[piecePosition.x][piecePosition.y] = BoardPiece();

				if (!CheckForCheck(tempBoard, boardPiece.colour))
				{
					if (piecePosition.y + pawnDirection == 0 || piecePosition.y + pawnDirection == 7)
					{
						moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE | TAKE_PIECE, PIECE_BISHOP));
						moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE | TAKE_PIECE, PIECE_KNIGHT));
						moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE | TAKE_PIECE, PIECE_ROOK));
						moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE | TAKE_PIECE, PIECE_QUEEN));
					}
					else
					{
						moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | TAKE_PIECE));
					}
				}
			}
		}

		//Ahead of selected pawn to the RIGHT.
		if(piecePosition.x < kBoardDimensions-1)
		{
			//Reset the board.
			tempBoard = boardToTest;

			int xPos = piecePosition.x+1;
			int yPos = piecePosition.y+pawnDirection;
			BoardPiece aheadRightPiece = tempBoard.currentLayout[xPos][yPos];
			if (aheadRightPiece.piece != PIECE_NONE && aheadRightPiece.colour != boardPiece.colour)
			{
				//Will this leave us in check? Only interested in check if its one of our moves.
				tempBoard.currentLayout[xPos][yPos] = tempBoard.currentLayout[piecePosition.x][piecePosition.y];
				tempBoard.currentLayout[piecePosition.x][piecePosition.y] = BoardPiece();

				if (!CheckForCheck(tempBoard, boardPiece.colour))
				{
					if (!CheckForCheck(tempBoard, boardPiece.colour))
					{
						if (piecePosition.y + pawnDirection == 0 || piecePosition.y + pawnDirection == 7)
						{
							moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE | TAKE_PIECE, PIECE_BISHOP));
							moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE | TAKE_PIECE, PIECE_KNIGHT));
							moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE | TAKE_PIECE, PIECE_ROOK));
							moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | PAWN_TO_PROMOTE | TAKE_PIECE, PIECE_QUEEN));
						}
						else
						{
							moves.push_back(Move(piecePosition, SDL_Point(xPos, piecePosition.y + pawnDirection), MOVE_PAWN | TAKE_PIECE));
						}
					}
				}
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::GetHorizontalAndVerticalMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves)
{
	Move move;

	//Vertical DOWN the board.
	for(int yPos = piecePosition.y+1; yPos < kBoardDimensions; yPos++)
	{
		//Keep checking moves until one is invalid.
		move = Move(piecePosition, SDL_Point(piecePosition.x, yPos));
		if(CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves) == false)
			break;
	}

	//Vertical UP the board.
	for(int yPos = piecePosition.y-1; yPos >= 0; yPos--)
	{
		//Keep checking moves until one is invalid.
		move = Move(piecePosition, SDL_Point(piecePosition.x, yPos));
		if(CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves) == false)
			break;
	}

	//Horizontal LEFT of the board.
	for(int xPos = piecePosition.x-1; xPos >= 0; xPos--)
	{
		//Keep checking moves until one is invalid.
		move = Move(piecePosition, SDL_Point(xPos, piecePosition.y));
		if(CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves) == false)
			break;
	}

	//Horizontal RIGHT of the board.
	for(int xPos = piecePosition.x+1; xPos < kBoardDimensions; xPos++)
	{
		//Keep checking moves until one is invalid.
		move = Move(piecePosition, SDL_Point(xPos, piecePosition.y));
		if(CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves) == false)
			break;
	}
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::GetDiagonalMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves)
{
	Move move;

	//ABOVE & LEFT
	for(int yPos = piecePosition.y-1, xPos = piecePosition.x-1; yPos >= 0 && xPos >= 0; yPos--, xPos--)
	{
		//Keep checking moves until one is invalid.
		move = Move(piecePosition, SDL_Point(xPos, yPos));
		if(CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves) == false)
			break;
	}

	//ABOVE & RIGHT
	for(int yPos = piecePosition.y-1, xPos = piecePosition.x+1; yPos >= 0 && xPos < kBoardDimensions; yPos--, xPos++)
	{
		//Keep checking moves until one is invalid.
		move = Move(piecePosition, SDL_Point(xPos, yPos));
		if(CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves) == false)
			break;
	}

	//BELOW & LEFT
	for(int yPos = piecePosition.y+1, xPos = piecePosition.x-1; yPos < kBoardDimensions && xPos >= 0; yPos++, xPos--)
	{
		//Keep checking moves until one is invalid.
		move = Move(piecePosition, SDL_Point(xPos, yPos));
		if(CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves) == false)
			break;
	}

	//BELOW & RIGHT
	for(int yPos = piecePosition.y+1, xPos = piecePosition.x+1; yPos < kBoardDimensions && xPos < kBoardDimensions; yPos++, xPos++)
	{
		//Keep checking moves until one is invalid.
		move = Move(piecePosition, SDL_Point(xPos, yPos));
		if(CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves) == false)
			break;
	}
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::GetKnightMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves)
{
	Move move;

	//Moves to the RIGHT.
	move = Move(piecePosition, SDL_Point(piecePosition.x+2, piecePosition.y+1));
	CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);

	move.to_Y = piecePosition.y-1;
	CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);

	//Moves to the LEFT.
	move.to_X = piecePosition.x-2;
	move.to_Y = piecePosition.y+1;
	CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);

	move.to_Y = piecePosition.y-1;
	CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);

	//Moves ABOVE.
	move.to_X = piecePosition.x+1;
	move.to_Y = piecePosition.y-2;
	CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);

	move.to_X = piecePosition.x-1;
	CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);

	//Moves BELOW.
	move.to_X = piecePosition.x+1;
	move.to_Y = piecePosition.y+2;
	CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);

	move.to_X = piecePosition.x-1;
	CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::GetKingMoveOptions(SDL_Point piecePosition, BoardPiece boardPiece, Board boardToTest, vector<Move>& moves)
{
	Move move;

	//Start at position top left of king and move across and down.
	for(int yPos = piecePosition.y-1; yPos <= piecePosition.y+1; yPos++)
	{
		for(int xPos = piecePosition.x-1; xPos <= piecePosition.x+1; xPos++)
		{
			if( (yPos >= 0 && yPos < kBoardDimensions) && (xPos >= 0 && xPos < kBoardDimensions) )
			{
				//Check if move is valid and store it. We dont care about the return value as we are only
				// checking one move in each direction.
				move = Move(piecePosition, SDL_Point(xPos, yPos));
				CheckMoveOptionValidityAndStoreMove(move, boardPiece.colour, boardToTest, moves);
			}
		}
	}

	if( boardPiece.colour == mTeamColour )
	{
		COLOUR opponentColour = mTeamColour == COLOUR_WHITE ? COLOUR_BLACK : COLOUR_WHITE;

		//Compile all the moves available to our opponent.
		vector<Move> allOpponentMoves = GetAllMoveOptions(boardToTest, opponentColour);

		BoardPiece king = boardToTest.currentLayout[piecePosition.x][piecePosition.y];

		//Can CASTLE if not in CHECK.
		if( !mInCheck && !king.hasMoved )
		{
			//CASTLE to the right.
			BoardPiece rightRook = boardToTest.currentLayout[piecePosition.x+3][piecePosition.y];

			if(rightRook.piece == PIECE_ROOK && !rightRook.hasMoved)
			{
				if( boardToTest.currentLayout[piecePosition.x+1][piecePosition.y].piece == PIECE_NONE &&
					boardToTest.currentLayout[piecePosition.x+2][piecePosition.y].piece == PIECE_NONE)
				{
					//Cannot CASTLE through a CHECK position.
					bool canCastle = true;
					for(unsigned int i = 0; i < allOpponentMoves.size(); i++)
					{
						if( (allOpponentMoves[i].to_X == piecePosition.x+2 && allOpponentMoves[i].to_Y == piecePosition.y) ||
							(allOpponentMoves[i].to_X == piecePosition.x+1 && allOpponentMoves[i].to_Y == piecePosition.y) )
						{
							canCastle = false;
						}
					}

					//Check if the final position is valid.
					if( canCastle )
						CheckMoveOptionValidityAndStoreMove(Move(piecePosition, SDL_Point(piecePosition.x+2, piecePosition.y)), boardPiece.colour, boardToTest, moves);
				}
			}

			//CASTLE to the left.
			BoardPiece leftRook = boardToTest.currentLayout[piecePosition.x-4][piecePosition.y];

			if (leftRook.piece == PIECE_ROOK && !leftRook.hasMoved)
			{
				BoardPiece leftRook = boardToTest.currentLayout[piecePosition.x - 4][piecePosition.y];

				if( boardToTest.currentLayout[piecePosition.x-1][piecePosition.y].piece == PIECE_NONE &&
					boardToTest.currentLayout[piecePosition.x-2][piecePosition.y].piece == PIECE_NONE &&
					boardToTest.currentLayout[piecePosition.x-3][piecePosition.y].piece == PIECE_NONE )
				{
					//Cannot CASTLE through a CHECK position.
					bool canCastle = true;
					for(unsigned int i = 0; i < allOpponentMoves.size(); i++)
					{
						if( (allOpponentMoves[i].to_X == piecePosition.x-1 && allOpponentMoves[i].to_Y == piecePosition.y) ||
							(allOpponentMoves[i].to_X == piecePosition.x-2 && allOpponentMoves[i].to_Y == piecePosition.y) ||
							(allOpponentMoves[i].to_X == piecePosition.x-3 && allOpponentMoves[i].to_Y == piecePosition.y) )
						{
							canCastle = false;
						}
					}

					//Check if the final position is valid.
					if( canCastle )
						CheckMoveOptionValidityAndStoreMove(Move(piecePosition, SDL_Point(piecePosition.x-2, piecePosition.y)), boardPiece.colour, boardToTest, moves);
				}
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------

bool ChessPlayer::CheckForCheck(Board boardToTest, COLOUR teamColour)
{
	SDL_Point kingPosition;
	//COLOUR opponentColour = teamColour == COLOUR_WHITE ? COLOUR_BLACK : COLOUR_WHITE;

	//Go through the board and find the KING's position.
	for(int xAxis = 0; xAxis < kBoardDimensions; xAxis++)
	{
		for(int yAxis = 0; yAxis < kBoardDimensions; yAxis++)
		{
			BoardPiece currentPiece = boardToTest.currentLayout[xAxis][yAxis];
			if(currentPiece.colour == teamColour && currentPiece.piece == PIECE_KING)
			{
				//Store our KING's position whilst we go through the board.
				kingPosition = SDL_Point(xAxis,yAxis);

				//Force double loop exit.
				xAxis = kBoardDimensions;
				yAxis = kBoardDimensions;
			}
		}
	}

	//Now we have the kings position lets check if it is under attack from anywhere.
	//Horizontal - Right
	int x = kingPosition.x;
	while(++x < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][kingPosition.y];
		if(currentPiece.piece != PIECE_NONE)
		{
			if( currentPiece.colour == teamColour)
				break;
			else if(currentPiece.piece == PIECE_QUEEN || currentPiece.piece == PIECE_ROOK)
				return true;
			else
				break;
		}
	}

	//Horizontal - Left
	x = kingPosition.x;
	while(--x >= 0)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][kingPosition.y];
		if(currentPiece.piece != PIECE_NONE)
		{
			if( currentPiece.colour == teamColour)
				break;
			else if(currentPiece.piece == PIECE_QUEEN || currentPiece.piece == PIECE_ROOK)
				return true;
			else
				break;
		}
	}

	//Veritcal - Up
	int y = kingPosition.y;
	while(--y >= 0)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[kingPosition.x][y];
		if(currentPiece.piece != PIECE_NONE)
		{
			if( currentPiece.colour == teamColour)
				break;
			else if(currentPiece.piece == PIECE_QUEEN || currentPiece.piece == PIECE_ROOK)
				return true;
			else
				break;
		}
	}

	//Veritcal - Down
	y = kingPosition.y;
	while(++y < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[kingPosition.x][y];
		if(currentPiece.piece != PIECE_NONE)
		{
			if( currentPiece.colour == teamColour)
				break;
			else if(currentPiece.piece == PIECE_QUEEN || currentPiece.piece == PIECE_ROOK)
				return true;
			else
				break;
		}
	}

	//Diagonal - Right Down
	x = kingPosition.x;
	y = kingPosition.y;
	while(++y < kBoardDimensions && ++x < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if(currentPiece.piece != PIECE_NONE)
		{
			if( currentPiece.colour == teamColour)
				break;
			else if(currentPiece.piece == PIECE_QUEEN || currentPiece.piece == PIECE_BISHOP)
				return true;
			else
				break;
		}
	}

	//Diagonal - Right Up
	x = kingPosition.x;
	y = kingPosition.y;
	while(--y >= 0 && ++x < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if(currentPiece.piece != PIECE_NONE)
		{
			if( currentPiece.colour == teamColour)
				break;
			else if(currentPiece.piece == PIECE_QUEEN || currentPiece.piece == PIECE_BISHOP)
				return true;
			else
				break;
		}
	}

	//Diagonal - Left Down
	x = kingPosition.x;
	y = kingPosition.y;
	while(++y < kBoardDimensions && --x >= 0)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if(currentPiece.piece != PIECE_NONE)
		{
			if( currentPiece.colour == teamColour)
				break;
			else if(currentPiece.piece == PIECE_QUEEN || currentPiece.piece == PIECE_BISHOP)
				return true;
			else
				break;
		}
	}

	//Diagonal - Left Up
	x = kingPosition.x;
	y = kingPosition.y;
	while(--y >= 0 && --x >= 0)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if(currentPiece.piece != PIECE_NONE)
		{
			if( currentPiece.colour == teamColour)
				break;
			else if(currentPiece.piece == PIECE_QUEEN || currentPiece.piece == PIECE_BISHOP)
				return true;
			else
				break;
		}
	}

	//Awkward Knight moves
	x = kingPosition.x+2;
	y = kingPosition.y+1;
	if(x < kBoardDimensions && y < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KNIGHT)
			return true;
	}

	x = kingPosition.x+2;
	y = kingPosition.y-1;
	if(x < kBoardDimensions && y >= 0)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KNIGHT)
			return true;
	}

	x = kingPosition.x+1;
	y = kingPosition.y+2;
	if(x < kBoardDimensions && y < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KNIGHT)
			return true;
	}

	x = kingPosition.x-1;
	y = kingPosition.y+2;
	if(x >= 0 && y < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KNIGHT)
			return true;
	}

	x = kingPosition.x-2;
	y = kingPosition.y+1;
	if(x >= 0 && y < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KNIGHT)
			return true;
	}

	x = kingPosition.x-2;
	y = kingPosition.y-1;
	if(x >= 0 && y >= 0)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KNIGHT)
			return true;
	}

	x = kingPosition.x-1;
	y = kingPosition.y-2;
	if(x >= 0 && y >= 0)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KNIGHT)
			return true;
	}

	x = kingPosition.x+1;
	y = kingPosition.y-2;
	if(x < kBoardDimensions && y >= 0)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KNIGHT)
			return true;
	}

	//Opponent King positions
	for(int yPos = kingPosition.y-1; yPos < kingPosition.y+2; yPos++)
	{
		for(int xPos = kingPosition.x-1; xPos < kingPosition.x+2; xPos++)
		{
			if((xPos >= 0 && xPos < kBoardDimensions) && (yPos >= 0 && yPos < kBoardDimensions))
			{
				BoardPiece currentPiece = boardToTest.currentLayout[xPos][yPos];
				//Must be the opponents king, as we will pass over it in this embedded loop.
				if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_KING)
					return true;
			}
		}
	}

	//Opponent Pawns
	int opponentPawnDirection = teamColour == COLOUR_WHITE ? -1 : 1;
	x = kingPosition.x+1;
	y = kingPosition.y+opponentPawnDirection;
	if(x < kBoardDimensions && y >= 0 && y < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_PAWN)
			return true;
	}

	x = kingPosition.x-1;
	y = kingPosition.y+opponentPawnDirection;
	if(x >= 0 && y >= 0 && y < kBoardDimensions)
	{
		BoardPiece currentPiece = boardToTest.currentLayout[x][y];
		if( currentPiece.colour != teamColour && currentPiece.piece == PIECE_PAWN)
			return true;
	}

	return false;
}

//--------------------------------------------------------------------------------------------------

bool ChessPlayer::CheckForCheckmate( Board boardToCheck, COLOUR teamColour )
{
	//If the king is in CHECK, and there are no moves, this is a CHECKMATE
	if(CheckForCheck(boardToCheck, teamColour))
	{
		vector<Move> moves = GetAllMoveOptions( boardToCheck, teamColour );

		//If there are no valid moves then this unfortunately is CHECKMATE
		if( moves.empty() )
			return true;
	}

	return false;
}

//--------------------------------------------------------------------------------------------------

bool ChessPlayer::CheckForStalemate( Board boardToCheck, COLOUR teamColour )
{

	if (boardToCheck.stalemateCounter >= kHalfTurnsUntilStalemate * 2) return true;

	//If the king is not in CHECK, can we actually make a move? If not then we are in a STALEMATE.
	if (!CheckForCheck(boardToCheck, teamColour))
	{
		vector<Move> moves = GetAllMoveOptions( boardToCheck, teamColour);

		//If there are no valid moves then this unfortunately is STALEMATE
		if( moves.empty() )
			return true;
	}

	return false;
}

//--------------------------------------------------------------------------------------------------

bool ChessPlayer::TakeATurn( SDL_Point mLastClickedLocation, Board* currentBoard )
{
	GetNumberOfLivingPieces(currentBoard);
	return MakeAMove(mLastClickedLocation, currentBoard, true);
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::EndTurn(Board* currentBoard)
{
	//Change move type.
	mTurnPhase = SELECT_A_PIECE;

	//Remove highlights.
	mHighlightPositions->clear();

	//Make all current player's pawns unavailable for en'passant. Opponent had their chance.
	ClearEnPassant(currentBoard);
}

//--------------------------------------------------------------------------------------------------

void ChessPlayer::RenderPawnPromotion(app::context & context, app::render_pass & pass)
{
	float halfHeight = (app::get_texture_size(mSelectAPieceTexture).second * 0.5f);
	float width = app::get_texture_size(mSelectAPieceTexture).first;
	SDL_FRect portionOfSpritesheet = {0, (static_cast<float>(mTeamColour)*halfHeight), width, halfHeight};

	pass.render_atlas(mSelectAPieceTexture, numeric::point(static_cast<float>(mPawnPromotionDrawPosition.x), static_cast<float>(mPawnPromotionDrawPosition.y)),
	{
		.region = portionOfSpritesheet,
	});
}

//--------------------------------------------------------------------------------------------------