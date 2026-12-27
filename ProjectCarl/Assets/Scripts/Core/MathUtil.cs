using System;

namespace ProjectCarl.Core
{
    /// <summary>
    /// Small math helpers shared by the whole simulation.
    /// The Core assembly deliberately avoids UnityEngine so the damage model can be
    /// unit-tested (or ported) without the engine installed.
    /// </summary>
    public static class MathUtil
    {
        public static float Clamp(float value, float min, float max)
        {
            if (value < min) return min;
            if (value > max) return max;
            return value;
        }

        public static float Clamp01(float value)
        {
            return Clamp(value, 0f, 1f);
        }

        public static float Lerp(float a, float b, float t)
        {
            return a + (b - a) * Clamp01(t);
        }

        public static float LerpUnclamped(float a, float b, float t)
        {
            return a + (b - a) * t;
        }

        public static float MoveTowards(float current, float target, float maxDelta)
        {
            float diff = target - current;
            if (Math.Abs(diff) <= maxDelta) return target;
            return current + Math.Sign(diff) * maxDelta;
        }

        public static float Map(float value, float inMin, float inMax, float outMin, float outMax)
        {
            if (Math.Abs(inMax - inMin) < 0.00001f) return outMin;
            float t = (value - inMin) / (inMax - inMin);
            return LerpUnclamped(outMin, outMax, t);
        }

        public static float Max(float a, float b)
        {
            return a > b ? a : b;
        }

        public static float Min(float a, float b)
        {
            return a < b ? a : b;
        }

        public static float Abs(float value)
        {
            return value < 0f ? -value : value;
        }

        public static float Sqrt(float value)
        {
            return (float)Math.Sqrt(value);
        }
    }
}
