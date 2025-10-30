#pragma once  

#define _USE_MATH_DEFINES  
#include <math.h>  
#include <string.h>  

class DelayLine
{
private:
	constexpr static int MaxDelayLen = 48000 * 2.0; // 2s  
	float buf[MaxDelayLen];
	int pos = 0;

public:
	DelayLine()
	{
		memset(buf, 0, sizeof(buf));
	}
	void Reset()
	{
		memset(buf, 0, sizeof(buf));
		pos = 0;
	}
	inline void WriteSample(float in, int delay)
	{
		buf[(pos + delay) % MaxDelayLen] = in;
		pos = (pos + 1) % MaxDelayLen; // 循环缓冲区  
	}
	inline float ReadSample()
	{
		return buf[pos];
	}
};
/*
//https://ccrma.stanford.edu/~jos/Interpolation/Farrow_Structure_Variable_Delay.html
class DelayLineTapLagrange //延迟线抽头
{
private:
	constexpr static float c0[6] = { 0.0f, 0.05f, -0.041666667f, -0.041666667f, 0.041666667f, -0.008333333f };
	constexpr static float c1[6] = { 0.0f, -0.25f, -0.041666667f, -0.083333333f, 0.333333333f, 0.041666667f };
	constexpr static float c2[6] = { 1.0f, 0.166666667f, -0.583333333f, 0.583333333f, -0.083333333f, -0.083333333f };
	constexpr static float c3[6] = { 0.0f, -0.5f, 0.666666667f, 0.083333333f, -0.333333333f, 0.083333333f };
	constexpr static float c4[6] = { 0.0f, 0.0f, -0.208333333f, 0.208333333f, 0.041666667f, -0.041666667f };
	constexpr static float c5[6] = { 0.0f, 0.0f, 0.008333333f, -0.008333333f, 0.0f, 0.008333333f };
	float y0 = 0, y1 = 0, y2 = 0, y3 = 0, y4 = 0, y5 = 0;

	DelayLine* delayLine;
public:
	DelayLineTapLagrange(DelayLine* delayLine)
	{
		this->delayLine = delayLine;
	}

	inline float ReadSample(float delay)
	{
		float y5 = delayLine->ReadSample(delay);

		float t = delay - (int)delay;

		float L0 = c0[0] + t * (c0[1] + t * (c0[2] + t * (c0[3] + t * (c0[4] + t * c0[5]))));
		float L1 = c1[0] + t * (c1[1] + t * (c1[2] + t * (c1[3] + t * (c1[4] + t * c1[5]))));
		float L2 = c2[0] + t * (c2[1] + t * (c2[2] + t * (c2[3] + t * (c2[4] + t * c2[5]))));
		float L3 = c3[0] + t * (c3[1] + t * (c3[2] + t * (c3[3] + t * (c3[4] + t * c3[5]))));
		float L4 = c4[0] + t * (c4[1] + t * (c4[2] + t * (c4[3] + t * (c4[4] + t * c4[5]))));
		float L5 = c5[0] + t * (c5[1] + t * (c5[2] + t * (c5[3] + t * (c5[4] + t * c5[5]))));

		float out = y0 * L0 + y1 * L1 + y2 * L2 + y3 * L3 + y4 * L4 + y5 * L5;

		y0 = y1;
		y1 = y2;
		y2 = y3;
		y3 = y4;
		y4 = y5;

		return out;
	}
};

//https://ccrma.stanford.edu/~jos/Interpolation/Allpass_Interpolated_Delay_Line.html
class DelayLineTapApf //延迟线抽头
{
private:
	float z = 0;
	DelayLine* delayLine;
public:
	DelayLineTapApf(DelayLine* delayLine)
	{
		this->delayLine = delayLine;
	}
	inline float ReadSample(float delay)
	{
		float x = delayLine->ReadSample(delay);
		float t = delay - (int)delay;
		float n = (1.0 - t) / (1.0 + t);
		float z1 = z;
		z = x - z1 * n;
		return z1 + z * n;
	}
};*/