module triangle;
import hittable;
import hitRecord;
import ray;
import random;
import constants;

public struct Triangle : Hittable {
    private float4 v0;
    private float4 v1;
    private float4 v2;
    private Material mat;

    public bool hit(Ray ray, float2 t, inout HitRecord rec, inout Random rand) {
        const float3 edge1 = v1.xyz - v0.xyz;
        const float3 edge2 = v2.xyz - v0.xyz;

        const float3 N = cross(edge1, edge2);
        // If the ray is parallel to the triangle, there is no intersection
        if (dot(N, ray.direction) >= 0.0) {
            return false;
        }

        const float3 q2 = cross(ray.direction, edge2);
        const float det = dot(edge1, q2);
        // If det is near zero, the ray is parallel to the triangle
        if (fabs(det) < EPSILON) {
            return false;
        }

        const float invDet = 1.0 / det;
        const float3 s = ray.origin - v0.xyz;
        const float u = invDet * dot(s, q2);
        // The intersection lies outside of the triangle
        if (u < -EPSILON || u - 1.0 > EPSILON) {
            return false;
        }

        const float3 q1 = cross(s, edge1);
        const float v = invDet * dot(ray.direction, q1);
        // The intersection lies outside of the triangle
        if (v < -EPSILON || u + v - 1.0 > EPSILON) {
            return false;
        }
        const float tHit = invDet * dot(edge2, q1);
        if (tHit < t.x || tHit > t.y) {
            return false;
        }

        if (tHit > EPSILON) {
            rec.uv = float2(u, v);
            rec.interval = tHit;
            rec.point = ray.at(tHit);
            rec.material = mat;
            rec.setFaceNormal(ray, normalize(N));
        }

        return true;
    }

};