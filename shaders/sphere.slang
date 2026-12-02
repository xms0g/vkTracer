module sphere;
import ray;
import hitRecord;
import material;
import texture;
import random;
import hittable;
import constants;
import onb;

public struct Sphere : Hittable {
    private float4 centerRadius;
    private float4 center2;
    private Material mat;

    public bool hit(Ray ray, float2 t, inout HitRecord rec, inout Random rand) {
        float3 activeMask = float3(any(center2 != 0.0));
        Ray center = Ray(centerRadius.xyz, (center2.xyz - centerRadius.xyz) * activeMask);
        
        float3 currentCenter = center.at(ray.time);
        float3 oc = currentCenter - ray.origin;
        float a = dot(ray.direction, ray.direction);
        float h = dot(ray.direction, oc);
        float c = dot(oc, oc) - centerRadius.w * centerRadius.w;
        float discriminant = h * h - a * c;

        if (discriminant < 0) {
            return false;
        }

        float sqrtd = sqrt(discriminant);

        // Find the nearest root that lies in the acceptable range.
        float root = (h - sqrtd) / a;
        if (root <= t.x || t.y <= root) {
            root = (h + sqrtd) / a;

            if (root <= t.x || t.y <= root)
                return false;
        }

        rec.interval = root;
        rec.point = ray.at(rec.interval);
        rec.material = mat;

        float3 outwardNormal = (rec.point - currentCenter) / centerRadius.w;
        rec.setFaceNormal(ray, outwardNormal);
        rec.uv = Texture::uvFromPoint(outwardNormal);

        return true;
    }

    public float pdfValue(float3 origin, float3 direction, inout Random rand) {
        HitRecord rec;

        if (!hit(Ray(origin, direction), float2(0.001, FLT_MAX), rec, rand))
            return 0;

        float distanceSq = dot(centerRadius.xyz - origin, centerRadius.xyz - origin);
        float cosThetaMax = sqrt(1 - centerRadius.w * centerRadius.w / distanceSq);
        float solidAngle = 2 * PI * (1 - cosThetaMax);

        return 1 / solidAngle;

    }

    public float3 random(float3 origin,  inout Random rand) {
        float3 direction = centerRadius.xyz - origin;
        float distanceSq = dot(direction, direction);
        ONB uvw = {direction};
        return uvw.transform(rand.randomToSphere(centerRadius.w, distanceSq));
    }
};