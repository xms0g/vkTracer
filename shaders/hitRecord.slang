module hitRecord;
import ray;
import texture;

public enum MaterialType: uint {
	Lambertian,
	Metal,
	Dielectric,
    DiffuseLight,
    Isotropic
};

public struct Material {
	private Texture tex;
	private MaterialType mt;
	private float f;
	private float ri;
	private uint padding;

    public property Texture texture {
        get { return tex; }
        set { tex = newValue; }
    }
    public property MaterialType type {
        get { return mt; }
        set { mt = newValue; }
    }
    public property float fuzz {
        get { return f; }
        set { f = newValue; }
    }
    public property float refIdx {
        get { return ri; }
        set { ri = newValue; }
    }
};

public struct HitRecord {
    private float3 p;
    private float3 n;
    private float t;
    private float2 uv_;
    private Material mat;
    private bool ff;

    public property float3 point {
        get { return p; }
        set { p = newValue; }
    }
    public property float3 normal {
        get { return n; }
        set { n = newValue; }
    }
    public property float interval {
        get { return t; }
        set { t = newValue; }
    }
    public property float2 uv {
        get { return uv_; }
        set { uv_ = newValue; }
    }
    public property Material material {
        get { return mat; }
        set { mat = newValue; }
    }
    public property bool frontFace {
        get { return ff; }
        set { ff = newValue; }
    }

    [mutating]
    public void setFaceNormal(Ray ray, float3 outwardNormal) {
        ff = dot(ray.direction, outwardNormal) < 0;
        n = ff ? outwardNormal : -outwardNormal;
    }
};