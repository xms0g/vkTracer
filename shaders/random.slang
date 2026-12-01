module random;
import constants;
__include "rng";

public struct Random {
    private RNG rng;

    public __init(uint seed) {
        rng = {seed};
    }

    [mutating]
    public float random() {
        return rng.nextFloat();
    }

    [mutating]
    float random(float min, float max) {
        return min + (max - min) * rng.nextFloat();
    }

    [mutating]
    public float3 randomUnitVector() {
        for(;;) {
            float3 p = float3(random(-1, 1), random(-1, 1), random(-1, 1));
            float lensq = dot(p, p);

            if (1e-8f < lensq && lensq <= 1) {
                return normalize(p);
            }
        }
    }

    [mutating]
    public float3 randomInUnitDisk() {
        for(;;) {
            float3 p = float3(random(-1, 1), random(-1, 1), 0.0);
            float lensq = dot(p, p);

            if (lensq < 1) {
                return p;
            }
        }
    }

    [mutating]
    public float3 randomOnHemisphere(const float3 N) {
        float3 onUnitSphere = randomUnitVector();

        if (dot(onUnitSphere, N) > 0.0) {
            return onUnitSphere;
        }

        return -onUnitSphere;
    }

    [mutating]
    public float3 randomCosineDirection() {
        float r1 = random();
        float r2 = random();

        float phi = 2*PI*r1;
        float x = cos(phi) * sqrt(r2);
        float y = sin(phi) * sqrt(r2);
        float z = sqrt(1-r2);

        return float3(x, y, z);
    }

    [mutating]
    public float3 randomToSphere(float radius, float distanceSquared) {
        float r1 = random();
        float r2 = random();

        float z = 1 + r2 * (sqrt(1 - radius*radius / distanceSquared) - 1);
        float phi = 2 * PI * r1;
        float x = cos(phi) * sqrt(1 - z*z);
        float y = sin(phi) * sqrt(1 - z*z);

        return float3(x, y, z);
    }

    [mutating]
    public float3 sampleSquare() {
        return float3(random() - 0.5, random() - 0.5, 0.0);
    }

    [mutating]
    public float3 sampleSquareStratified(int si, int sj, float recipSqrtSpp) {
        // Returns the vector to a random point in the square sub-pixel specified by grid
        // indices si and sj for an idealized unit square pixel [-.5,-.5] to [+.5,+.5].

        float px = ((si + random()) * recipSqrtSpp) - 0.5;
        float py = ((sj + random()) * recipSqrtSpp) - 0.5;

        return float3(px, py, 0);
    }
};