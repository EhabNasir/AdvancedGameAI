//------------------------------------------------------------------------
//  Author: Paul Roberts 2016
//------------------------------------------------------------------------

#pragma once

#include <iostream>
using namespace::std;

//File paths.
const string kChessBoardPath				= "Images/ChessBoard.png";
const string kChessWhitePiecesPath			= "Images/WhitePieces.png";
const string kChessBlackPiecesPath			= "Images/BlackPieces.png";
const string kSelectedChessPiecePath		= "Images/SelectedPieceHighlight.png";
const string kChessSquareRedHighlightPath	= "Images/SquareHighlight.png";
const string kChessSquareBlueHighlightPath	= "Images/PreviousMoveHighlight.png";
const string kChessGameStatesPath			= "Images/GameState.png";
const string kChessSelectAPiecePath			= "Images/SelectAPiece.png";

//Screen dimensions.
const int kChessScreenWidth					= 416;		//In pixels.
const int kChessScreenHeight				= 416;

const int kChessPieceDimensions				= 52;		//Width & Height of image in pixels
const int kBoardDimensions					= 8;		//8x8 grid.

//PreTurn text.
const float	kPreTurnTextTime				= 1.5f;
const int kPreTurnTextWidth					= 240;
const int kPreTurnTextHeight				= 52;

//Number of turns without a capture or a pawn being moved before forced stalemate
const int kHalfTurnsUntilStalemate				= 50;

const std::string FENStartPositions = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

//Midgame - White to play
const std::string TypicalMidgame = "r2q1rk1/ppp2ppp/2np1n2/4p3/2BPP3/2N2N2/PPP2PPP/R1BQ1RK1 w - - 0 8";
const std::string WhiteAdvantage = "r1b2rk1/pp3ppp/2n1pn2/2qp4/3P4/2PBPN2/PP3PPP/R1BQ1RK1 w - - 1 11";

//Midgame - Black to play
const std::string UnabalancedAttack = "r3r1k1/pp1n1ppp/2pbpn2/q2p4/3P4/2NBPN2/PPQ2PPP/R4RK1 b - - 3 13";
const std::string ClosedDefences = "r2q1rk1/1pp1bppp/p1np1n2/4p3/2PPP3/2N1BN2/PP3PPP/R2Q1RK1 b - - 2 10";

//Endgame - White to play
const std::string KingPawnEndgame = "8/8/3k4/3p4/3P4/8/4K3/8 w - - 0 1";

//Endgame - Black to play
const std::string KingPawnRace = "8/4k3/4p3/8/8/3P4/4K3/8 b - - 0 1";