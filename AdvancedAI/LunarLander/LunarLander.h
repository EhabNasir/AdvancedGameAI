//------------------------------------------------------------------------
//  Author: Paul Roberts 2017
//------------------------------------------------------------------------

#ifndef LUNARLANDER_H
#define LUNARLANDER_H

#include "SDLGame/app.h"
#include "Commons.h"

//---------------------------------------------------------------

class LunarLander
{
//---------------------------------------------------------------
public:
	LunarLander(app::context& context, Vector2D startPosition, Rect2D platform);
	~LunarLander();

	virtual void		Update(float deltaTime);
	virtual void		UpdateAdjustedBoundingBox();

	void				Render(app::render_pass& pass);
	void				Reset();

	Vector2D			GetPosition()														{return mPosition;}
	Vector2D			GetStartPosition()													{return mStartPosition;}
	Vector2D			GetCentralPosition();
	double				GetSpeed()															{return mVelocity.Length();}

	void				TurnLeft();
	void				TurnRight();
	void				Thrust();

	bool				IsAlive()															{return mAlive;}
	bool				HasLanded()															{return mLanded;}

	double				GetRotationAngle()													{return mRotationAngle;}
	double				GetSurvivalTime()													{return mSurvivalTime;}

//---------------------------------------------------------------
protected:
	void RotateByRadian(float radian);
	std::vector<Vector2D> GetAdjustedBoundingBox();

//---------------------------------------------------------------
private:
	bool HasCollidedWithScreenEdge();
	bool HasCollidedWithPlatform();
	bool HasTouchedDownSafely();

//---------------------------------------------------------------
protected:
	std::shared_ptr<SDL_Texture>		mAliveTexture;
	std::shared_ptr<SDL_Texture>		mDeadTexture;
	std::shared_ptr<SDL_Texture>		mLandedTexture;
	std::shared_ptr<SDL_Texture>		mThrustTexture;

	bool			mAlive;
	bool			mLanded;

	bool			mThrusting;
	float			mThrustingTime;

	Vector2D		mStartPosition;
	Vector2D		mPosition;
	Vector2D		mVelocity;
	Vector2D		mHeading;
	float			mRotationAngle;
	float			mSurvivalTime;

	std::vector<Vector2D> mAdjustedBoundingBox;

	Rect2D			mLandingPlatform;
};

//---------------------------------------------------------------

#endif //LUNARLANDER_H