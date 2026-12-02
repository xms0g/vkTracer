module pdf;
import constants;
import random;
import onb;
import hittable;
import quad;

public interface IPDF {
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
    private uint64_t address;
    private float3 origin;

    public __init(uint64_t address, float3 origin){
        this.address = address;
        this.origin = origin;
    }

    public float value(float3 direction, inout Random rand) {
        Quad* q = (Quad*) address;
        return q->pdfValue(origin, direction, rand);
    }

    public float3 generate(inout Random rand) {
        Quad* q = (Quad*) address;
        return q->random(origin, rand);
    }
};

public struct MixPDF : IPDF {
    private IPDF p0;
    private IPDF p1;

    public __init(IPDF p0, IPDF p1) {
        this.p0 = p0;
        this.p1 = p1;
    }

    public float value(float3 direction, inout Random rand) {
        return 0.5 * p0.value(direction, rand) + 0.5 * p1.value(direction, rand);
    }

    public float3 generate(inout Random rand) {
        if (rand.random() < 0.5)
            return p0.generate(rand);
        else
            return p1.generate(rand);
    }

};