#version 300 es
precision highp float;
precision highp int;

struct Camera {
    vec3 pos;
    vec3 forward;
    vec3 right;
    vec3 up;
};

struct Plane {
    vec3 point;
    vec3 normal;
    vec3 color;
};

struct Sphere {
    vec3 center;
    float radius;
    vec3 color;
    int type; // 0: opaque, 1: reflective, 2: refractive
};

struct Light {
    vec3 position;
    vec3 direction;
    vec3 color;
    float shininess;
    float cutoff; // if > 0.0 then spotlight else directional light
};

struct HitInfo {
    vec3 rayOrigin;
    vec3 rayDir;
    float t;
    vec3 baseColor;
    int inside; // 1 if inside the sphere, 0 otherwise
    vec3 hitPoint;
    vec3 normal;
    int type; // 0: diffuse, 1: reflective
};

const int TYPE_DIFFUSE = 0;
const int TYPE_REFLECTIVE = 1;
const int TYPE_REFRACTIVE = 2;

const int MAX_SPHERES = 16;
const int MAX_LIGHTS = 4;
const int MAX_DEPTH = 5;

// בונוס: צללים, מראות וזכוכית. false מציג רק את החלק הבסיסי.
const bool BONUS = true;

const float INFINITY = 1e20;     // "אין פגיעה"
const float EPSILON = 1e-3;      // הזזה קטנה, כדי שקרן לא תפגע במשטח שממנו יצאה
const vec3 AMBIENT = vec3(0.1);  // אין uniform לאמביינט, אז קבוע
const float SPECULAR = 0.7;      // K_S, כמו בחלק 1
const float GLASS_INDEX = 1.5;   // מקדם השבירה של זכוכית

in vec2 vUV;
out vec4 FragColor;

uniform float uTime;
uniform ivec2 uResolution; // width and height of canvas


uniform Camera cam;
uniform Sphere uSpheres[MAX_SPHERES];
uniform int uNumSpheres;

uniform Light uLights[MAX_LIGHTS];
uniform int uNumLights;

uniform Plane uPlane;

vec3 checkerboardColor(vec3 rgbColor, vec3 hitPoint) {
    // Checkerboard pattern
    float scaleParameter = 2.0;
    float checkerboard = 0.0;
    if (hitPoint.x < 0.0) {
    checkerboard += floor((0.5 - hitPoint.x) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.x / scaleParameter);
    }
    if (hitPoint.z < 0.0) {
    checkerboard += floor((0.5 - hitPoint.z) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.z / scaleParameter);
    }
    checkerboard = (checkerboard * 0.5) - float(int(checkerboard * 0.5));
    checkerboard *= 2.0;
    if (checkerboard > 0.5) {
    return 0.5 * rgbColor;
    }
    return rgbColor;
}

// כמו בחלק 1, אבל a = 1 כי הכיוון באורך 1. מחזיר את ה-t הקרוב שלפני הקרן, או -1.
float intersectSphere(vec3 origin, vec3 dir, Sphere sphere) {
    vec3 oc = origin - sphere.center;
    float b = 2.0 * dot(dir, oc);
    float c = dot(oc, oc) - sphere.radius * sphere.radius;
    float discriminant = b * b - 4.0 * c;
    if (discriminant < 0.0) {
        return -1.0;
    }
    float root = sqrt(discriminant);
    float t1 = (-b - root) / 2.0; // כניסה
    if (t1 > EPSILON) {
        return t1;
    }
    float t2 = (-b + root) / 2.0; // יציאה: הקרן התחילה בתוך הכדור
    if (t2 > EPSILON) {
        return t2;
    }
    return -1.0;
}

// מציבים את הקרן במשוואת המישור ומבודדים את t
float intersectPlane(vec3 origin, vec3 dir, Plane plane) {
    float denominator = dot(plane.normal, dir);
    if (abs(denominator) < 1e-6) {
        return -1.0; // הקרן מקבילה למישור
    }
    float t = dot(plane.point - origin, plane.normal) / denominator;
    if (t > EPSILON) {
        return t;
    }
    return -1.0;
}

/* intersects scene. gets ray origin and direction, returns hit data*/
HitInfo intersectScene(vec3 rayOrigin, vec3 rayDir) {
    HitInfo hit;
    hit.rayOrigin = rayOrigin;
    hit.rayDir = rayDir;
    hit.t = INFINITY;
    hit.baseColor = vec3(0.0);
    hit.inside = 0;
    hit.hitPoint = vec3(0.0);
    hit.normal = vec3(0.0);
    hit.type = TYPE_DIFFUSE;

    // אין ירושה ב-GLSL, אז הכדורים והמישור נבדקים בנפרד.
    // גבול קבוע ו-break, כי לא כל דרייבר מקבל לולאה עד uniform.
    int nearestSphere = -1;
    for (int i = 0; i < MAX_SPHERES; i++) {
        if (i >= uNumSpheres) break;
        float t = intersectSphere(rayOrigin, rayDir, uSpheres[i]);
        if (t > 0.0 && t < hit.t) {
            hit.t = t;
            nearestSphere = i;
        }
    }

    float tPlane = intersectPlane(rayOrigin, rayDir, uPlane);
    bool planeIsNearest = tPlane > 0.0 && tPlane < hit.t;
    if (planeIsNearest) {
        hit.t = tPlane;
    }

    if (hit.t >= INFINITY) {
        return hit; // לא פגענו בכלום
    }
    hit.hitPoint = rayOrigin + hit.t * rayDir;

    if (planeIsNearest) {
        hit.normal = uPlane.normal;
        hit.baseColor = checkerboardColor(uPlane.color, hit.hitPoint);
        hit.type = TYPE_DIFFUSE;
    } else {
        Sphere sphere = uSpheres[nearestSphere];
        hit.normal = (hit.hitPoint - sphere.center) / sphere.radius; // מצביע החוצה
        hit.baseColor = sphere.color;
        hit.type = sphere.type;
    }

    // הנורמל צריך לפנות אל הקרן. אם לא, פגענו מבפנים (או במישור מלמטה).
    if (dot(hit.normal, rayDir) > 0.0) {
        hit.normal = -hit.normal;
        if (!planeIsNearest) {
            hit.inside = 1;
        }
    }
    return hit;
}

// בונוס: רק עצם שנמצא לפני האור מסתיר אותו
bool isInShadow(vec3 point, vec3 toLight, float lightDistance) {
    HitInfo blocker = intersectScene(point, toLight);
    return blocker.t < lightDistance;
}

/* calculates color based on hit data */
// Phong כמו בחלק 1. ה-shininess שייך כאן לאור, כי כך main.js שולח אותו.
vec3 calcColor(HitInfo hit) {
    if (hit.t >= INFINITY) {
        return vec3(0.0); // רקע שחור
    }

    vec3 N = hit.normal;
    vec3 V = -hit.rayDir; // הכיוון אל העין
    vec3 color = AMBIENT * hit.baseColor;

    for (int i = 0; i < MAX_LIGHTS; i++) {
        if (i >= uNumLights) break;
        Light light = uLights[i];

        vec3 L;              // הכיוון מהנקודה אל האור
        float lightDistance; // עד כמה רחוק בודקים חסימות
        if (light.cutoff > 0.0) {
            // ספוט: רק בתוך החרוט
            L = normalize(light.position - hit.hitPoint);
            lightDistance = length(light.position - hit.hitPoint);
            if (dot(-L, light.direction) < light.cutoff) continue;
        } else {
            // כיווני: אותו כיוון בכל מקום, ורחוק בלי סוף
            L = -light.direction;
            lightDistance = INFINITY;
        }

        float diffuse = dot(N, L);
        if (diffuse <= 0.0) continue; // האור מגיע מאחורי המשטח

        // מזיזים קצת החוצה, אחרת קרן הצל פוגעת במשטח עצמו
        if (BONUS && isInShadow(hit.hitPoint + EPSILON * N, L, lightDistance)) continue;

        vec3 R = reflect(-L, N);
        float specular = pow(max(dot(V, R), 0.0), light.shininess);
        color += (hit.baseColor * diffuse + SPECULAR * specular) * light.color;
    }
    return color;
}

// בונוס: מראות וזכוכית. אין רקורסיה ב-GLSL, אבל מראה וזכוכית לא מוסיפות צבע משלהן,
// אז מספיקה לולאה שמעדכנת את הקרן עד שהיא פוגעת בעצם רגיל.
vec3 traceRay(vec3 origin, vec3 dir) {
    for (int depth = 0; depth < MAX_DEPTH; depth++) {
        HitInfo hit = intersectScene(origin, dir);

        if (hit.t >= INFINITY) {
            return vec3(0.0); // הקרן יצאה מהסצנה: רקע שחור
        }
        if (!BONUS || hit.type == TYPE_DIFFUSE) {
            return calcColor(hit); // עצם רגיל: כאן הקרן נעצרת
        }

        if (hit.type == TYPE_REFLECTIVE) {
            // R = D - 2(D.N)N
            dir = reflect(dir, hit.normal);
            origin = hit.hitPoint + EPSILON * hit.normal;
        } else {
            // סנל: eta = n1 / n2. נכנסים 1 / 1.5, יוצאים 1.5.
            float eta = (hit.inside == 1) ? GLASS_INDEX : 1.0 / GLASS_INDEX;
            vec3 refracted = refract(dir, hit.normal, eta);
            if (dot(refracted, refracted) < 1e-6) {
                // החזרה פנימית מלאה (refract מחזיר אפס): כמו מראה
                dir = reflect(dir, hit.normal);
                origin = hit.hitPoint + EPSILON * hit.normal;
            } else {
                // עוברים לצד השני, אז מזיזים נגד הנורמל
                dir = refracted;
                origin = hit.hitPoint - EPSILON * hit.normal;
            }
        }
    }
    return vec3(0.0); // יותר מדי צעדים: שחור, כמו בחלק 1
}

/* scales UV coordinates based on resolution
 * uv given uv are [0, 1] range
 * returns new coordinates where y range [-1, 1] and x scales according to window resolution
 */
vec2 scaleUV(vec2 uv) {
    vec2 scaled = uv * 2.0 - 1.0; // מ-[0,1] ל-[-1,1]
    // בלי יחס הרוחב הכדורים נמתחים. float() כי GLSL לא ממיר int לבד.
    float aspect = float(uResolution.x) / float(uResolution.y);
    scaled.x *= aspect;
    return scaled;
}

void main() {
    vec2 uv = scaleUV(vUV);
    vec3 rayDir = normalize(cam.forward + uv.x * cam.right + uv.y * cam.up);

    // בלי הבונוס זה רק intersectScene ואז calcColor
    vec3 color = traceRay(cam.pos, rayDir);

    FragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
