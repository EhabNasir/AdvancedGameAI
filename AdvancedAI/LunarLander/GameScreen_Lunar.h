//------------------------------------------------------------------------
//  Author: Paul Roberts 2017
//------------------------------------------------------------------------

#ifndef _GAMESCREEN_LUNAR_H
#define _GAMESCREEN_LUNAR_H

#include "LunarConstants.h"
#include "Commons.h"
#include "SDLGame/app.h"

using namespace::std;

class LunarLander;

enum LunarAction
{
	LunarAction_None = 0,
	LunarAction_LunarThrust,
	LunarAction_LunarLeft,
	LunarAction_LunarRight,

	LunarAction_MaxActions
};

class GameScreen_Lunar
{
//--------------------------------------------------------------------------------------------------
public:
	GameScreen_Lunar(app::context& context);
	~GameScreen_Lunar();

	void Render(app::render_pass& pass);
	void Update(app::context const& context, float const & deltaTime);

//--------------------------------------------------------------------------------------------------
protected:

	//TODO: Students to code these functions.
	void GenerateRandomChromosomes()					;//{;}
	void ClearChromosomes()								;//{;}

	void UpdateAILanders(float const & deltaTime)		;//{;}
	void CalculateFitness()								;//{;}
	
	void Selection()									;//{;}
	void Crossover()									;//{;}
	void Mutation()										;//{;}
	void RestartGA()									;//{;}

	void SaveSolution()									;//{;}

//--------------------------------------------------------------------------------------------------
private:
	app::texture mPlatform;
	Vector2D	 mPlatformPosition;
	LunarLander* mLunarLander;

	//-----------------------------------
	LunarLander* mAILanders[kNumberOfAILanders];
	LunarAction  mChromosomes[kNumberOfAILanders][kNumberOfChromosomeElements];
	double		 mFitnessValues[kNumberOfAILanders];
	LunarAction  mSelectedAIChromosomes[kNumberOfAILanders][kNumberOfChromosomeElements];
	int			 mCurrentAction;
	float		 mAccumulatedDeltaTime;
	int			 mGeneration;
	//-----------------------------------

	bool		 mPause;
	bool		 mAIOn;

	bool		 mAllowMutation;
};

//--------------------------------------------------------------------------------------------------
#endif //_GAMESCREEN_LUNAR_H