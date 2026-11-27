module onb;

public struct ONB {
    private float3 axis[3];

    public __init(float3 n) {
        axis[2] = normalize(n);
        float3 a = (fabs(axis[2].x) > 0.9) ? float3(0,1,0) : float3(1,0,0);
        axis[1] = normalize(cross(axis[2], a));
        axis[0] = cross(axis[2], axis[1]);
    }

    public property float3 u {
        get { return axis[0]; }
    }
    public property float3 v {
        get { return axis[1]; }
    }
    public property float3 w {
        get { return axis[2]; }
    }

    public float3 transform(float3 v) {
        // Transform from basis coordinates to local space.
        return (v.x * axis[0]) + (v.y * axis[1]) + (v.z * axis[2]);
    }

};