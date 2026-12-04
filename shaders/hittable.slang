module hittable;
import random;
import ray;
import hitRecord;

public interface Hittable {
    bool hit(Ray ray, float2 t, inout HitRecord rec, inout Random rand);
};

public interface Sampleable {
    float pdfValue(float3 origin, float3 direction, inout Random rand);
    float3 random(float3 origin, inout Random rand);
};

public enum HittableType : uint {
    Sphere,
    Quad,
    Volume,
    Triangle,
    BVHNode
};

public struct HittableRef {
    private uint64_t addr;
    private HittableType t;
    private uint padding;

    public property uint64_t address {
        get { return addr; }
        set { addr = newValue; }
    }
    public property HittableType type {
        get { return t; }
        set { t = newValue; }
    }
};