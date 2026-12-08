//------------------------------------------------------------------------
//  Author: Paul Roberts 2017
//------------------------------------------------------------------------

#include "GameScreen_Lunar.h"
#include <stdlib.h>
#include "LunarConstants.h"
#include "LunarLander.h"
#include <time.h>
#include <fstream>
#include "SDLGame/numeric.h"
#include "Commons.h"
#include "Collisions.h"
//--------------------------------------------------------------------------------------------------

//
#define ACTIONDELTATIME 16.0f

GameScreen_Lunar::GameScreen_Lunar(app::context& context)
{
	srand(static_cast <unsigned> (time(0)));

	//Set up the platform to land on.
	mPlatform = context.load_image("Images/Platform.png", SDL_SCALEMODE_NEAREST);

	//Create a lunar lander to use for tests.
	mPlatformPosition = Vector2D(198,430);

	//Player controlled lander.
	mLunarLander = new LunarLander(context, Vector2D(400, 125), Rect2D({ mPlatformPosition.x, mPlatformPosition.y, kPlatformWidth, kPlatformHeight }));

	//AI controlled landers.
	mGeneration = 0;
	GenerateRandomChromosomes();
	for(int i = 0; i < kNumberOfAILanders; i++)
		mAILanders[i] = new LunarLander(context, Vector2D(400, 125), Rect2D({ mPlatformPosition.x, mPlatformPosition.y, kPlatformWidth, kPlatformHeight }));
	RestartGA();
	mAllowMutation = true;
	mAccumulatedDeltaTime = 0;
	//-------------------------------------

	//Start game in frozen state.
	mPause = true;

	//Start game in player control.
	mAIOn = false;
}

//--------------------------------------------------------------------------------------------------

GameScreen_Lunar::~GameScreen_Lunar()
{
	delete mLunarLander;
	mLunarLander = NULL;
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::Render(app::render_pass& pass)
{
	pass.render_sprite(mPlatform, numeric::point(mPlatformPosition.x, mPlatformPosition.y), {});

	if(mAIOn)
	{
		for(int i = 0; i < kNumberOfAILanders; i++)
			mAILanders[i]->Render(pass);
	}
	else
		mLunarLander->Render(pass);
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::Update(app::context const & context, float const & deltaTime)
{
	if (context.keys().is_pressed(SDL_SCANCODE_SPACE))
	{
		mPause = !mPause;
		SDL_Log("Pause toggled to %s", mPause ? "On" : "Off");
	}
	if (context.keys().is_pressed(SDL_SCANCODE_A))
	{
		mAIOn = !mAIOn;
		SDL_Log("AI toggled to %s", mAIOn ? "On" : "Off");
	}
	if (context.keys().is_pressed(SDL_SCANCODE_LEFT))
	{
		mLunarLander->TurnLeft();
	}
	if (context.keys().is_pressed(SDL_SCANCODE_RIGHT))
	{
		mLunarLander->TurnRight();
	}
	if (context.keys().is_pressed(SDL_SCANCODE_UP))
	{
		SDL_Log("Thrust");
		mLunarLander->Thrust();
	}

	if (mPause) return;

	mAccumulatedDeltaTime += deltaTime;
	if (mAccumulatedDeltaTime > 0.5f)
	{
		//Reset the count.
		mAccumulatedDeltaTime = 0;

		if (!mAIOn)
			mLunarLander->Update(ACTIONDELTATIME);
		else
		{
			UpdateAILanders(ACTIONDELTATIME);
		}
	}
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::GenerateRandomChromosomes()
{
	for(int lander = 0; lander < kNumberOfAILanders; lander++)
	{
		for(int action = 0; action < kNumberOfChromosomeElements; action++)
		{
			mChromosomes[lander][action] = (LunarAction)(rand()%LunarAction_MaxActions);
		}
	}
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::ClearChromosomes()
{
	for(int lander = 0; lander < kNumberOfAILanders; lander++)
	{
		for(int action = 0; action < kNumberOfChromosomeElements; action++)
		{
			mChromosomes[lander][action] = LunarAction_None;
		}
	}
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::UpdateAILanders(float const & deltaTime)
{
	int numberDeadOrLanded = 0;

	for (int i = 0; i < kNumberOfAILanders; i++)
	{
		mAILanders[i]->Update(deltaTime);

		if (!mAILanders[i]->IsAlive() || mAILanders[i]->HasLanded())
			numberDeadOrLanded++;
	}

	//Are all finished?
	if (numberDeadOrLanded == kNumberOfAILanders)
	{
		bool landed = true;
		for (int i = 0; i < kNumberOfAILanders; i++)
		{
			if (!mAILanders[i]->HasLanded())
			{
				landed = false;
			}
		}
		
		if (landed)
		{
			mPause = true;
			SaveSolution();
		}
		else
		{
			CalculateFitness();
		}

		return;
	}

	//Move on to the next action in the Chromosomes.
	mCurrentAction++;
	if (mCurrentAction >= kNumberOfChromosomeElements)
		return;

	//Assign all actions to landers.
	for (int i = 0; i < kNumberOfAILanders; i++)
	{
		switch (mChromosomes[i][mCurrentAction])
		{
			case LunarAction_LunarLeft:
				mAILanders[i]->TurnLeft();
			break;

			case LunarAction_LunarRight:
				mAILanders[i]->TurnRight();
			break;

			case LunarAction_LunarThrust:
				mAILanders[i]->Thrust();
			break;
		}
	}
}
//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::CalculateFitness()
{
	//TODO
	Selection();
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::Selection()
{
	//TODO
	Crossover();
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::Crossover()
{
	//TODO
	Mutation();
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::Mutation()
{
	//TODO
	RestartGA();
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::RestartGA()
{
	if(mGeneration >= 500)
	{
		GenerateRandomChromosomes();
		mGeneration = 0;
		mAllowMutation = true;
		SDL_Log("---FAILED (Restart)---");
	}

	for(int i = 0; i < kNumberOfAILanders; i++)
	{
		mFitnessValues[i] = 0.0f;
		mAILanders[i]->Reset();
	}

	mAccumulatedDeltaTime = 0;
	mCurrentAction		  = 0;
	//mPause				  = true;
	//cout << "Paused" << endl;
	mGeneration++;
	SDL_Log("---GENERATION %i", mGeneration);	
}

//--------------------------------------------------------------------------------------------------

void GameScreen_Lunar::SaveSolution()
{
	//Output the solution of the first chromosome - They should all match at the point we output so it
	//shouldn't matter which chromosome is used for the solution.
	ofstream outFile("Solution.txt");
	if(outFile.is_open())
	{
		for(int action = 0; action < kNumberOfChromosomeElements; action++)
		{
			switch(mChromosomes[0][action])
			{
				case LunarAction_None:
					outFile << "0";
				break;
			
				case LunarAction_LunarThrust:
					outFile << "1";
				break;

				case LunarAction_LunarLeft:
					outFile << "2";
				break;

				case LunarAction_LunarRight:
					outFile << "3";
				break;
			}
		
			outFile << ",";
		}

		outFile << endl << "Generations taken: " << mGeneration;
		outFile << endl << "Platform start (" << mPlatformPosition.x << "," << mPlatformPosition.y << ")";
		outFile << endl << "Ship start (" << mAILanders[0]->GetStartPosition().x << "," << mAILanders[0]->GetStartPosition().y << ")";

		outFile.close();

		SDL_Log("Generations taken: %i \n", mGeneration);
		SDL_Log("Platform start (%f, %f)", mPlatformPosition.x, mPlatformPosition.y);
		SDL_Log("Ship start (%f %f)", mAILanders[0]->GetStartPosition().x, mAILanders[0]->GetStartPosition().y);

	}
}

//--------------------------------------------------------------------------------------------------
