module quad;
import hitRecord;
import aabb;
import ray;
import random;
import hittable;
import constants;

public struct Quad : Hittable, Sampleable {
 	private float4 Q;
	private float4 u;
	private float4 v;
	private float4 n;
	private float4 w;
	private float4 areaD;
	private Material mat;

    public bool hit(Ray ray, float2 t, inout HitRecord rec, inout Random rand) {
        float denom = dot(n.xyz, ray.direction);
        if (fabs(denom) < 1e-8) {
            return false;
        }

        float tHit = (areaD.y - dot(n.xyz, ray.origin)) / denom;
        if (tHit < t.x || tHit > t.y) {
            return false;
        }

        float3 intersection = ray.at(tHit);
        float3 planarHitPointVector = intersection - Q.xyz;
        float alpha = dot(w.xyz, cross(planarHitPointVector, v.xyz));
        float beta = dot(w.xyz, cross(u.xyz, planarHitPointVector));

        if (alpha < 0.0 || alpha > 1.0 || beta < 0.0 || beta > 1.0) {
            return false;
        }

        rec.uv = float2(alpha, beta);
        rec.interval = tHit;
        rec.point = intersection;
        rec.material = mat;
        rec.setFaceNormal(ray, n.xyz);

        return true;
    }

    float pdfValue(float3 origin, float3 direction, inout Random rand) {
        HitRecord rec;

        if (!hit(Ray(origin, direction), float2(0.001, FLT_MAX), rec, rand))
            return 0;

        float distanceSq = rec.interval * rec.interval * dot(direction, direction);
        float cosine = fabs(dot(direction, rec.normal) / length(direction));

        return distanceSq / (cosine * areaD.x);
    }

    float3 random(float3 origin, inout Random rand) {
        float3 p = Q.xyz + (rand.random() * u.xyz) + (rand.random() * v.xyz);
        return p - origin;
    }
};