module camera;
import ray;
import random;
import config;

public struct Camera {
    private float3 center;
    private float3 defocusDiskU;
    private float3 defocusDiskV;
    private float3 pixel00Loc;
    private float3 pixDeltaU;
    private float3 pixDeltaV;

    public __init(float3 center, float3 front, float3 right, float3 up, uint width, uint height) {
        this.center = center;
        float theta = radians(VFOV);
        float h = tan(theta / 2);
        float viewportHeight = 2.0 * h * FOCUS_DIST;
        float viewportWidth = viewportHeight * (float(width)/height);
        float3 viewportU = right * viewportWidth;
        float3 viewportV = -up * viewportHeight;

        this.pixDeltaU = viewportU / width;
        this.pixDeltaV = viewportV / height;

        float3 viewportUpperLeft = center + (FOCUS_DIST * front) - viewportU/2 - viewportV/2;

        this.pixel00Loc = viewportUpperLeft + 0.5 * (pixDeltaU + pixDeltaV);

        float defocusRadius = FOCUS_DIST * tan(radians(DEFOCUS_ANGLE / 2));
        this.defocusDiskU = right * defocusRadius;
        this.defocusDiskV = up * defocusRadius;
    }

    [mutating]
    public Ray getRay(int x, int y, int si, int sj, inout Random rand) {
        float3 offset = rand.sampleSquareStratified(si, sj, RECIP_SQRT_SPP);
        float3 pixelSample = pixel00Loc + (pixDeltaU * (x + offset.x)) + (pixDeltaV * (y + offset.y));

        float3 rayOrig = DEFOCUS_ANGLE <= 0 ? center : defocusDiskSample(rand);
        float3 rayDir = normalize(pixelSample - rayOrig);
        float rayTime = rand.random();
        return {rayOrig, rayDir, rayTime};
    }

    float3 defocusDiskSample(inout Random rand) {
        // Returns a random point in the camera defocus disk.
        float3 p = rand.randomInUnitDisk();
        return center + (p[0] * defocusDiskU) + (p[1] * defocusDiskV);
    }
};