module material;
import ray;
import hitRecord;
import random;
import constants;
import onb;
import pdf;

public struct ScatterRecord {
    private float3 atten;
    private IPDF p;
    private bool skipP;
    private Ray skipPR;

    public property float3 attenuation {
        get { return atten; }
        set { atten = newValue; }
    }
    public property IPDF pdf {
        get { return p; }
        set { p = newValue; }
    }
    public property bool skipPDF {
        get { return skipP; }
        set { skipP = newValue; }
    }
    public property Ray skipPDFRay {
        get { return skipPR; }
        set { skipPR = newValue; }
    }
};

namespace Lambertian {
    bool scatter(Ray in, HitRecord rec, inout ScatterRecord srec) {
        srec.attenuation = rec.material.texture.sample(rec.uv, rec.point);
        srec.pdf = CosinePDF(rec.normal);
        srec.skipPDF = false;
        return true;
    }

    float scatterPDF(Ray in, HitRecord rec, inout Ray scattered) {
        float cosTheta = dot(rec.normal, normalize(scattered.direction));
        return max(0.0, cosTheta) / PI;
    }
};

namespace Metal {
    bool scatter(Ray in, HitRecord rec, inout ScatterRecord srec, inout Random rand) {
        float fuzz = min(rec.material.fuzz, 1.0);
        float3 reflected = normalize(reflect(in.direction, rec.normal));

        if (fuzz > 0.0) {
            reflected = normalize(reflected + fuzz * rand.randomUnitVector());
        }
        
        srec.attenuation = rec.material.texture.sample(rec.uv, rec.point);
        srec.skipPDF = true;
        srec.skipPDFRay = Ray(rec.point, reflected, in.time);
        return true;
    }
};

namespace Dielectric {
    bool scatter(Ray in, HitRecord rec, inout ScatterRecord srec, inout Random rand) {
        srec.attenuation = {1.0, 1.0, 1.0};
        srec.skipPDF = true;

        float ri = rec.frontFace ? (1.0/rec.material.refIdx) : rec.material.refIdx;
        float3 unitDir = normalize(in.direction);
        float cosTheta = min(dot(-unitDir, rec.normal), 1.0);
        float sinTheta = sqrt(1.0 - cosTheta * cosTheta);

        float3 dir;
        if (ri * sinTheta > 1.0 || reflectance(cosTheta, ri) > rand.random()) {
            dir = reflect(unitDir, rec.normal);
        } else {
            dir = refract(unitDir, rec.normal, ri);
        }
     
        srec.skipPDFRay = Ray(rec.point, dir, in.time);
        return true;
    }

    float reflectance(float cosine, float refractionIndex) {
        float r0 = (1 - refractionIndex) / (1 + refractionIndex);
        r0 = r0 * r0;
        return r0 + (1 - r0) * pow((1 - cosine), 5);
    }
}

namespace Isotropic {
    bool scatter(Ray in, HitRecord rec, inout ScatterRecord srec) {
        srec.attenuation = rec.material.texture.sample(rec.uv, rec.point);
        srec.pdf = SpherePDF();
        srec.skipPDF = false;
        return true;
    }

    float scatterPDF(Ray in, HitRecord rec, inout Ray scattered) {
        return 1 / (4 * PI);
    }
}

public bool scatter(Ray ray, HitRecord rec, inout ScatterRecord srec, inout Random rand) {
    if (rec.material.type == MaterialType::Lambertian) {
        return Lambertian::scatter(ray, rec, srec);
    }

    if (rec.material.type == MaterialType::Metal) {
        return Metal::scatter(ray, rec, srec, rand);
    }

    if (rec.material.type == MaterialType::Dielectric) {
        return Dielectric::scatter(ray, rec, srec, rand);
    }

    if (rec.material.type == MaterialType::Isotropic) {
        return Isotropic::scatter(ray, rec, srec);
    }

    return false;
}

public float scatterPDF(Ray ray, HitRecord rec, inout Ray scattered) {
    if (rec.material.type == MaterialType::Lambertian) {
        return Lambertian::scatterPDF(ray, rec, scattered);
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