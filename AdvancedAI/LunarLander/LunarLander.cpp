//------------------------------------------------------------------------
//  Author: Paul Roberts 2017
//------------------------------------------------------------------------

#include "LunarLander.h"
#include "LunarConstants.h"
#include <iostream>
#include "C2DMatrix.h"
#include "Collisions.h"

using namespace::std;

//--------------------------------------------------------------------------------------------------

LunarLander::LunarLander(app::context& context, Vector2D startPosition, Rect2D platform)
{
	mAdjustedBoundingBox.resize(4);

	mLandingPlatform = platform;

	mAliveTexture = context.load_image("Images/Lander.png", SDL_SCALEMODE_NEAREST);
	mDeadTexture = context.load_image("Images/LanderRed.png", SDL_SCALEMODE_NEAREST);
	mLandedTexture = context.load_image("Images/LanderGreen.png", SDL_SCALEMODE_NEAREST);
	mThrustTexture = context.load_image("Images/Thrust.png", SDL_SCALEMODE_NEAREST);

	mStartPosition = startPosition;

	Reset();
}

//--------------------------------------------------------------------------------------------------

LunarLander::~LunarLander()
{
}

//--------------------------------------------------------------------------------------------------

void LunarLander::Update(float deltaTime)
{
	if(mAlive && !mLanded)
	{
		mSurvivalTime   += deltaTime;
		mVelocity.y		+= kGravity;
		mPosition		+= mVelocity*deltaTime;

		//Visual effects for thrusting.
		if(mThrusting)
		{
			mThrustingTime += deltaTime;

			if(mThrustingTime > kThrustDuration)
				mThrusting = false;
		}

		//Has the lander hit the screen edges or the landing platform?
		if(HasCollidedWithScreenEdge())
			mAlive = false;
		else if(HasCollidedWithPlatform())
		{
			if(HasTouchedDownSafely())
				mLanded = true;
			else
				mAlive = false;
		}
	}

	UpdateAdjustedBoundingBox();
}

//--------------------------------------------------------------------------------------------------

void LunarLander::Render(app::render_pass& pass)
{
	if (!mAlive)
	{
		pass.render_sprite(mDeadTexture, numeric::point(mPosition.x, mPosition.y), {
			.rotation = mRotationAngle
			});
		return;
	}

	if (mLanded)
	{
		pass.render_sprite(mLandedTexture, numeric::point(mPosition.x , mPosition.y), {
			.rotation = mRotationAngle
			});
		return;
	}

	pass.render_sprite(mAliveTexture, numeric::point(mPosition.x, mPosition.y), {
			.rotation = mRotationAngle
			});

	//Add the thrust image if thrusting.
	if (mThrusting)
	{
		pass.render_sprite(mThrustTexture, numeric::point(mPosition.x , mPosition.y), {
			.rotation = mRotationAngle
			});
	}
}

//--------------------------------------------------------------------------------------------------

Vector2D LunarLander::GetCentralPosition()
{
	Vector2D centre = Vector2D(mPosition.x+(kLunarLanderWidthHeight * 0.5f), mPosition.y+(kLunarLanderWidthHeight *0.5f));
	return centre;
}

//--------------------------------------------------------------------------------------------------

void LunarLander::RotateByRadian(float radian)
{
	float degrees = RadsToDegs(radian);
	mRotationAngle += degrees;
	if(mRotationAngle > 360.0f)
		mRotationAngle -= 360.0f;
	else if(mRotationAngle < 0.0f)
		mRotationAngle += 360.0f;
  
	//Usee a rotation matrix to rotate the player's heading
	C2DMatrix RotationMatrix;
  
	//Calculate the direction of rotation.
	RotationMatrix.Rotate(radian);	

	//Get the new fire direction.
	RotationMatrix.TransformVector2Ds(mHeading);
}

std::vector<Vector2D> LunarLander::GetAdjustedBoundingBox()
{
	return mAdjustedBoundingBox;
}

//--------------------------------------------------------------------------------------------------

void LunarLander::TurnLeft()
{
	if(mAlive && !mLanded)
	{
		RotateByRadian(-0.2f);
	}
}

//--------------------------------------------------------------------------------------------------

void LunarLander::TurnRight()
{
	if(mAlive && !mLanded)
	{
		RotateByRadian(0.2f);
	}
}

//--------------------------------------------------------------------------------------------------

void LunarLander::Thrust()
{
	if(mAlive && !mLanded)
	{
		//Add to the velocity the thrust value * new heading.
		mVelocity		+= mHeading*kThrust;

		//Visual effects.
		mThrusting		= true;
		mThrustingTime	= 0.0f;
	}
}

//--------------------------------------------------------------------------------------------------

void LunarLander::Reset()
{
	mPosition		 = mStartPosition;

	UpdateAdjustedBoundingBox();

	mLanded			 = false;
	mAlive			 = true;
	mVelocity		 = Vector2D();
	mHeading		 = Vector2D(0.0f, -1.0f);
	mRotationAngle	 = 0.0f;
	mSurvivalTime	 = 0.0;
	mThrusting		 = false;
	mThrustingTime	 = 0.0f;
}

//--------------------------------------------------------------------------------------------------

bool LunarLander::HasCollidedWithScreenEdge()
{
	if( mPosition.x < 0.0f ||
		mPosition.x + kLunarLanderWidthHeight > kLunarScreenWidth ||
		mPosition.y < 0.0f ||
		mPosition.y + kLunarLanderWidthHeight > kLunarScreenHeight )
	{
		return true;
	}
	else
	{
		return false;
	}
}

//--------------------------------------------------------------------------------------------------

bool LunarLander::HasCollidedWithPlatform()
{
	vector<Vector2D> rect = GetAdjustedBoundingBox();
	if (Collisions::TriangleRectangleCollision(rect[1], rect[2], rect[3], mLandingPlatform) || 
		Collisions::TriangleRectangleCollision(rect[0], rect[1], rect[3], mLandingPlatform))
		return true;

	//Failed the checks.
	return false;

}

//--------------------------------------------------------------------------------------------------

bool LunarLander::HasTouchedDownSafely()
{
	if(
		(std::floor(mRotationAngle) == 0.0f || mRotationAngle == 360.0f) &&
		mVelocity.Length() < kLandingSpeed &&																												//Correct descent speed.
		(mRotationAngle == 0.0f || mRotationAngle == 360.0f) &&																								//No rotation.
		/*mPosition.y-mAliveTexture->GetHeight() < mLandingPlatform.y &&	*/																					//Above the platform.
		Collisions::PointInBox(Vector2D(mPosition.x, mPosition.y+kLunarLanderWidthHeight), mLandingPlatform) && 								//Both sides of the lander are on the platform.
		Collisions::PointInBox(Vector2D(mPosition.x + kLunarLanderWidthHeight, mPosition.y+ kLunarLanderWidthHeight), mLandingPlatform) )
	{
		return true;
	}
	else
	{
		return false;
	}
}

//--------------------------------------------------------------------------------------------------

void LunarLander::UpdateAdjustedBoundingBox()
{
	//Return texture size - Override for more precise collision.
	//This assumes there is only one image on the texture.
	Vector2D center = GetCentralPosition();
	float    halfWidth = (float)kLunarLanderWidthHeight*0.5f;
	float    halfHeight = (float)kLunarLanderWidthHeight *0.5f;

	float minX = (float)center.x - halfWidth;
	float minY = (float)center.y - halfHeight;

	float maxX = (float)center.x + halfWidth;
	float maxY = (float)center.y + halfHeight;

	double botLeftXRotated = (minX - center.x) * cos(mRotationAngle * SDL_PI_F / 180) - (minY - center.y) * sin(mRotationAngle * SDL_PI_F / 180);
	double botLeftYRotated = (minX - center.x) * sin(mRotationAngle * SDL_PI_F / 180) + (minY - center.y) * cos(mRotationAngle * SDL_PI_F / 180);

	double botRightXRotated = (maxX - center.x) * cos(mRotationAngle * SDL_PI_F / 180) - (minY - center.y) * sin(mRotationAngle * SDL_PI_F / 180);
	double botRightYRotated = (maxX - center.x) * sin(mRotationAngle * SDL_PI_F / 180) + (minY - center.y) * cos(mRotationAngle * SDL_PI_F / 180);

	double topRightXRotated = (maxX - center.x) * cos(mRotationAngle * SDL_PI_F / 180) - (maxY - center.y) * sin(mRotationAngle * SDL_PI_F / 180);
	double topRightYRotated = (maxX - center.x) * sin(mRotationAngle * SDL_PI_F / 180) + (maxY - center.y) * cos(mRotationAngle * SDL_PI_F / 180);

	double topLeftXRotated = (minX - center.x) * cos(mRotationAngle * SDL_PI_F / 180) - (maxY - center.y) * sin(mRotationAngle * SDL_PI_F / 180);
	double topLeftYRotated = (minX - center.x) * sin(mRotationAngle * SDL_PI_F / 180) + (maxY - center.y) * cos(mRotationAngle * SDL_PI_F / 180);

	Vector2D rotatedRect[4];
	rotatedRect[0] = Vector2D(static_cast<float>(botLeftXRotated), static_cast<float>(botLeftYRotated)) + center; //Bottom Left
	rotatedRect[1] = Vector2D(static_cast<float>(botRightXRotated), static_cast<float>(botRightYRotated)) + center; //Bottom Right
	rotatedRect[2] = Vector2D(static_cast<float>(topRightXRotated), static_cast<float>(topRightYRotated)) + center; //Top Right
	rotatedRect[3] = Vector2D(static_cast<float>(topLeftXRotated), static_cast<float>(topLeftYRotated)) + center; //Top Left

	mAdjustedBoundingBox[0] = rotatedRect[0];
	mAdjustedBoundingBox[1] = rotatedRect[1];
	mAdjustedBoundingBox[2] = rotatedRect[2];
	mAdjustedBoundingBox[3] = rotatedRect[3];
}

//--------------------------------------------------------------------------------------------------