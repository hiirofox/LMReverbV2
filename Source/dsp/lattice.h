#pragma once

#define _USE_MATH_DEFINES
#include <math.h>

template<int MaxDelayLen>
class DelayLine
{
private:
	float dat[MaxDelayLen] = { 0 };
	float out = 0;
	int time1 = 0, time2 = 0, updateTime = 0;
	float gradient = 0;
	float dt = 1.0 / 50.0;
	int pos = 0;
public:
	DelayLine()
	{
	}
	void SetGradientRate(float rate)
	{
		dt = rate;
	}
	inline void SetDelayTime(float t)
	{
		updateTime = t;
	}
	int GetMaxDelay()
	{
		return MaxDelayLen;
	}
	inline float ReadSample()
	{
		return out;
	}
	inline void WriteSample(float val, int delay)
	{
		dat[pos] = val;

		int index1 = (MaxDelayLen + pos - time1) % MaxDelayLen;
		int index2 = (MaxDelayLen + pos - time2) % MaxDelayLen;
		out = dat[index1] + (dat[index2] - dat[index1]) * gradient;
		gradient += dt;
		if (gradient >= 1.0)
		{
			gradient -= 1.0;
			time1 = time2;
			time2 = updateTime;
			updateTime = delay;
		}

		pos = (pos + 1) % MaxDelayLen;
	}
};

template<int MaxDelayLen>
class DelayAPF :public DelayLine<MaxDelayLen>
{
private:
	float out = 0;
public:
	DelayAPF() :DelayLine<MaxDelayLen>()
	{
	}
	inline float ReadSample()
	{
		return out;
	}
	inline void WriteSample(float in, float a, int delay)
	{
		out = DelayLine::ReadSample();
		in += out * a; // APF feedback
		out -= in * a; // APF output
		DelayLine::WriteSample(in, delay);
	}
};

class ReverbSVF
{
private:
	float f, q_inv;
	float hp = 0, bp = 0, lp = 0;
public:
	ReverbSVF()
	{
		f = 0.0f;
	}
	void SetFilterParam(float ctof)
	{
		f = ctof;
		q_inv = 1.0 / 0.707;
	}

	inline void ProcessIn(float in)
	{
		hp = in - q_inv * bp - lp;
		bp += hp * f;
		lp += bp * f;
	}
	inline float GetLP() const { return lp; }
	inline float GetHP() const { return hp; }
};

class ReverbAPF
{
private:
	constexpr static int MaxAPFNum = 1;
	float z1[MaxAPFNum] = { 0 };
	float z2[MaxAPFNum] = { 0 };
public:
	void Reset()
	{
		for (int i = 0; i < MaxAPFNum; ++i)
		{
			z1[i] = 0;
			z2[i] = 0;
		}
	}
	inline float Process(float in, float a)
	{
		for (int i = 0; i < MaxAPFNum; ++i)
		{
			in += z2[i] * a;
			float out = z2[i] - in * a;
			z2[i] = z1[i];
			z1[i] = in;
			in = out;
		}
		return in;
	}
};

class LMReverbV2
{
private:
	constexpr static int NumStages = 6; // Number of stages in the lattice filter
	constexpr static int MaxReverbDelay = 5220; // Maximum delay length for the reverb
	constexpr static int MaxPreDelay = 48000; // Maximum pre-delay length

	DelayAPF<MaxReverbDelay> delayLines[NumStages]; // Delay lines for each stage
	DelayLine<MaxPreDelay> predelayl, predelayr; // Pre-delay lines for left and right channels

	//ReverbSVF lpfbl, lpfbr;
	//ReverbSVF lpoutl, lpoutr;

	float feedback, room, diffEarly, diffusion, cross, dry, wet, attack;

	int preDelay = 1;
	int delaytimes[NumStages]; // Delay times for each stage, can be set externally

	void UpdataRoom()
	{
		srand(27182818);
		for (int i = 0; i < NumStages / 2; i++)
		{
			float randv1 = (float)((rand() * rand()) % 100000) / 100000.0;
			float randv2 = (float)((rand() * rand()) % 100000) / 100000.0;
			//float randv = (float)i / (NumStages / 2);
			//float v = 1.0 * 0.45 + randv * 0.55;
			float v1 = 1.0 * 0.7 + randv1 * 0.3;
			float v2 = 1.0 * 0.7 + randv2 * 0.3;
			//float v = 1.0 * 0.5 + randv * 0.5;
			//float v = 1.0 * 0.3 + randv * 0.7;

			v1 = v1 * room * MaxReverbDelay;
			v2 = v2 * room * MaxReverbDelay;
			delaytimes[i] = v1;//l
			delaytimes[i + NumStages / 2] = v2;//r
		}
	}
	float toStates[NumStages] = { 0.0f };
	inline float LatticeTo(float to, int i)
	{
		float out = delayLines[i].ReadSample();
		return toStates[i] = to + out * diffusion;
	}
	inline float LatticeFrom(float& from, int i)
	{
		float out = delayLines[i].ReadSample();
		//delayLines[i].WriteSample(from * feedback, modv[i], delaytimes[i]);
		delayLines[i].WriteSample(from * feedback, diffEarly, delaytimes[i] * (modv[i] + 1.0));
		return out - toStates[i] * diffusion;
	}

	float fbvl = 0, fbvr = 0;
	const int tapL1 = NumStages * 1 / 4;//抽头L
	const int tapR1 = NumStages * 3 / 4;//抽头R

	float modv[NumStages] = { 0 }, modt[NumStages] = { 0 };
	float modRateVector[NumStages] = { 0.0f }; // Modulation vector for each stage
	float modrate = 1.0 / 48000.0, moddeep = 0.5;

	constexpr static int CostableSize = 2048;
	float costable[CostableSize] = { 0 };
public:
	LMReverbV2()
		: feedback(0), room(0.5), diffusion(0), dry(0.5f), wet(0.5f)
	{
		UpdataRoom();
		for (int i = 0; i < NumStages; i++)
		{
			float v = (float)((rand() * rand()) % 10000) / 10000.0 * (rand() % 2 ? 1 : -1);
			modRateVector[i] = 0.5 + v * 0.5;
		}
		/*
		for (int i = 0; i < NumStages; i++)
		{
			delayLines[i].Reset();
		}*/

		for (int i = 0; i < CostableSize; i++)
		{
			costable[i] = cosf((float)i / CostableSize * 2.0 * M_PI);
		}
	}
	void SetFeedback(float time)//0 -> 40s
	{
		this->feedback = std::powf(0.001f, room / time / 5.0);
	}
	void SetLowPass(float lpfb, float lpout)
	{
		/*
		lpfb = lpfb * lpfb * 0.80;
		lpout = lpout * lpout * 0.99;
		lpfbl.SetFilterParam(lpfb);
		lpfbr.SetFilterParam(lpfb);
		lpoutl.SetFilterParam(lpout);
		lpoutr.SetFilterParam(lpout);*/
	}
	void SetAttack(float attack) { this->attack = attack; }
	void SetMix(float wet) { this->dry = 1.0 - wet; this->wet = wet; }
	//void SetDry(float dry) { this->dry = dry; }
	//void SetWet(float wet) { this->wet = wet; }

	void SetCross(float cross) { this->cross = (1.0 - cross) * 0.5; }
	void SetDiffusion(float early, float diffusion) { this->diffEarly = -early * 0.5; this->diffusion = -diffusion * 0.50; }
	void SetRoom(float room)//0 -> 100%
	{
		room /= 100.0;
		room = (1000.0 + room * 4000.0) / 5000.0;
		if (this->room != room)
		{
			this->room = room;
			UpdataRoom();
		}
	}
	void SetPreDelay(float preDelayTime)//ms
	{
		float preDelay = preDelayTime * 48.0f; // Convert ms to samples at 48kHz
		if (preDelay < 1.0f) preDelay = 1.0f;
		else if (preDelay > predelayl.GetMaxDelay() - 1) preDelay = (float)(predelayl.GetMaxDelay() - 1);
		if (this->preDelay != (int)preDelay)
		{
			this->preDelay = (int)preDelay;
		}
	}
	void SetModRateDeep(float modrate, float moddeep)//modrate:hz , moddeep:100%
	{
		this->modrate = modrate / 48000.0;
		this->moddeep = moddeep / 100.0 * 0.05;
	}
	void ProcessBlock(const float* inl, const float* inr, float* outl, float* outr, int numSamples)
	{
		int halfNumStages = NumStages / 2;
		for (int i = 0; i < numSamples; ++i)
		{
			float vl = inl[i], vr = inr[i];

			float newfbl = fbvr + vl;
			float newfbr = fbvl + vr;

			float outlv = toStates[tapL1] / 2.0;
			float outrv = toStates[tapR1] / 2.0;
			//float outlv = delayLines[tapL1].ReadSample();
			//float outrv = delayLines[tapR1].ReadSample();
			float atvl = 0;
			float atvr = 0;
			for (int i = 0; i < halfNumStages; i++)
			{
				atvl += delayLines[i].DelayLine::ReadSample();
				atvr += delayLines[i + halfNumStages].DelayLine::ReadSample();
			}
			atvl /= halfNumStages;
			atvr /= halfNumStages;
			outlv = outlv + (atvl - outlv) * attack;//明天再修
			outrv = outrv + (atvr - outrv) * attack;
			outlv *= wet;
			outrv *= wet;

			predelayl.WriteSample(outlv, preDelay);//pre delay
			predelayr.WriteSample(outrv, preDelay);
			outlv = predelayl.ReadSample();
			outrv = predelayr.ReadSample();
			//之后可以给outlv和outrv做damp。
			float outlv2 = outrv * cross + outlv * (1.0 - cross);
			float outrv2 = outlv * cross + outrv * (1.0 - cross);
			outl[i] = vl * dry + outlv2;
			outr[i] = vr * dry + outrv2;

			fbvl = newfbl;//之后可以给newfbl和newfbr做out eq
			fbvr = newfbr;

			for (int j = 0; j < NumStages; j++)
			{
				modv[j] = costable[(int)(modt[j] * (CostableSize - 1))] * moddeep;
				modt[j] += modrate * modRateVector[j];
				modt[j] -= (int)modt[j];
			}

			for (int j = 0; j < NumStages / 2; j++)
			{
				fbvl = LatticeTo(fbvl, j);
			}
			for (int j = NumStages / 2 - 1; j >= 0; j--)
			{
				fbvl = LatticeFrom(fbvl, j);
			}
			for (int j = NumStages / 2; j < NumStages; j++)
			{
				fbvr = LatticeTo(fbvr, j);
			}
			for (int j = NumStages - 1; j >= NumStages / 2; j--)
			{
				fbvr = LatticeFrom(fbvr, j);
			}

		}
	}
};