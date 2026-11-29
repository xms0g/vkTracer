module pdf;
import constants;
import random;
import onb;
import hittable;

interface IPDF {
    float value(float3 direction, inout Random rand);

    float3 generate(inout Random rand);
};

public struct SpherePDF : IPDF {
    float value(float3 direction, inout Random rand) {
        return 1 / (4 * PI);
    }

    public float3 generate(inout Random rand) {
        return rand.randomUnitVector();
    }
};

public struct CosinePDF : IPDF {
    private ONB uvw;

    public __init(float3 w) {
        this.uvw = {w};
    }

    public float value(float3 direction, inout Random rand) {
        float cosineTheta = dot(normalize(direction), uvw.w);
        return max(0, cosineTheta/PI);
    }

    public float3 generate(inout Random rand) {
        return uvw.transform(rand.randomCosineDirection());
    }
};

public struct HittablePDF : IPDF {
    private Hittable objects;
    private float3 origin;

    public __init(Hittable objects, float3 origin){
        this.objects = objects;
        this.origin = origin;
    }

    double value(float3 direction, inout Random rand) {
        return objects.pdfValue(origin, direction, rand);
    }

    float3 generate(inout Random rand) {
        return objects.random(origin, rand);
    }
};