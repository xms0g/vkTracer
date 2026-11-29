module material;
import ray;
import hitRecord;
import random;
import constants;
import onb;

namespace Lambertian {
    bool scatter(Ray in,
                HitRecord rec, 
                inout float3 attenuation, 
                inout Ray scattered, 
                inout float pdf, 
                inout Random rand) {
        ONB uvw = {rec.normal};
        float3 scatterDir = uvw.transform(rand.randomCosineDirection());

        scattered = {rec.point, normalize(scatterDir), in.time};
        attenuation = rec.material.texture.sample(rec.uv, rec.point);
        pdf = dot(uvw.w, scattered.direction) / PI;
        return true;
    }

    float scatterPDF(Ray in, HitRecord rec, inout Ray scattered) {
        float cosTheta = dot(rec.normal, normalize(scattered.direction));
        return max(0.0, cosTheta) / PI;
    }
};

namespace Metal {
    bool scatter(Ray in,
                HitRecord rec, 
                inout float3 attenuation, 
                inout Ray scattered, 
                inout float pdf, 
                inout Random rand) {
        float fuzz = min(rec.material.fuzz, 1.0);
        float3 reflected = reflect(in.direction, rec.normal);
        reflected = normalize(reflected) + (fuzz * rand.randomUnitVector());
        scattered = {rec.point, reflected, in.time};
        attenuation = rec.material.texture.sample(rec.uv, rec.point);
        return (dot(scattered.direction, rec.normal) > 0);
    }

    float scatterPDF(Ray in, HitRecord rec, inout Ray scattered) {
        return 1.0;
    }
};

namespace Dielectric {
    bool scatter(Ray in,
                HitRecord rec, 
                inout float3 attenuation, 
                inout Ray scattered, 
                inout float pdf, 
                inout Random rand) {
        attenuation = {1.0, 1.0, 1.0};
        float ri = rec.frontFace ? (1.0/rec.material.refractionIndex) : rec.material.refractionIndex;
        float3 unitDir = normalize(in.direction);
        float cosTheta = min(dot(-unitDir, rec.normal), 1.0);
        float sinTheta = sqrt(1.0 - cosTheta * cosTheta);

        float3 dir;
        if (ri * sinTheta > 1.0 || reflectance(cosTheta, ri) > rand.random()) {
            dir = reflect(unitDir, rec.normal);
        } else {
            dir = refract(unitDir, rec.normal, ri);
        }
        scattered = {rec.point, dir, in.time};
        return true;
    }

    float scatterPDF(Ray in, HitRecord rec, inout Ray scattered) {
        return 1.0;
    }

    float reflectance(float cosine, float refractionIndex) {
        float r0 = (1 - refractionIndex) / (1 + refractionIndex);
        r0 = r0 * r0;
        return r0 + (1 - r0) * pow((1 - cosine), 5);
    }
}

namespace Isotropic {
    bool scatter(Ray in,
                HitRecord rec, 
                inout float3 attenuation, 
                inout Ray scattered, 
                inout float pdf, 
                inout Random rand) {
        scattered = {rec.point, rand.randomUnitVector(), in.time};
        attenuation = rec.material.texture.sample(rec.uv, rec.point);
        pdf = 1 / (4 * PI);
        return true;
    }

    float scatterPDF(Ray in, HitRecord rec, inout Ray scattered) {
        return 1 / (4 * PI);
    }
}

public bool scatter(Ray ray,
                    HitRecord rec,
                    inout float3 attenuation,
                    inout Ray scattered,
                    inout float pdf, 
                    inout Random rand) {
    if (rec.material.type == MaterialType::Lambertian) {
        return Lambertian::scatter(ray, rec, attenuation, scattered, pdf, rand);
    }

    if (rec.material.type == MaterialType::Metal) {
        return Metal::scatter(ray, rec, attenuation, scattered, pdf, rand);
    }

    if (rec.material.type == MaterialType::Dielectric) {
        return Dielectric::scatter(ray, rec, attenuation, scattered, pdf, rand);
    }

    if (rec.material.type == MaterialType::Isotropic) {
        return Isotropic::scatter(ray, rec, attenuation, scattered, pdf, rand);
    }

    return false;
}

public float scatterPDF(Ray ray, HitRecord rec, inout Ray scattered) {
    if (rec.material.type == MaterialType::Lambertian) {
        return Lambertian::scatterPDF(ray, rec, scattered);
    }

    if (rec.material.type == MaterialType::Metal) {
        return Metal::scatterPDF(ray, rec, scattered);
    }

    if (rec.material.type == MaterialType::Dielectric) {
        return Dielectric::scatterPDF(ray, rec, scattered);
    }

    if (rec.material.type == MaterialType::Isotropic) {
        return Isotropic::scatterPDF(ray, rec, scattered);
    }

    return 0.0;
}

public float3 emitted(HitRecord rec) {
    if (rec.material.type == MaterialType::DiffuseLight) {
        if (!rec.frontFace)
            return float3(0.0);
        return rec.material.texture.sample(rec.uv, rec.point);
    }

    return float3(0.0);
}