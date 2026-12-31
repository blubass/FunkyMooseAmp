#define JUCE_SNAP_TO_ZERO(n) if (! ((n) < -1.0e-8f || (n) > 1.0e-8f)) (n) = 0;
