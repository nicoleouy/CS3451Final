#include "Common.h"
#include "OpenGLCommon.h"
#include "OpenGLMarkerObjects.h"
#include "OpenGLBgEffect.h"
#include "OpenGLMesh.h"
#include "OpenGLViewer.h"
#include "OpenGLWindow.h"
#include "TinyObjLoader.h"
#include "OpenGLSkybox.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <unordered_set>
#include <vector>
#include <string>
#include <cmath>

#ifndef __Main_cpp__
#define __Main_cpp__

#ifdef __APPLE__
#define CLOCKS_PER_SEC 100000
#endif

// Draw light after the bodies, testing scene depth without writing to it.
class JellyGlow : public OpenGLTriangleMesh
{
public:
    void Display() const override
    {
        GLboolean depthWrite;
        glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWrite);
        const GLboolean blending = glIsEnabled(GL_BLEND);
        GLint src, dst;
        glGetIntegerv(GL_BLEND_SRC_RGB, &src);
        glGetIntegerv(GL_BLEND_DST_RGB, &dst);
        glDepthMask(GL_FALSE);
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);
        OpenGLTriangleMesh::Display();
        glBlendFunc(src, dst);
        if (!blending) glDisable(GL_BLEND);
        glDepthMask(depthWrite);
    }
};

class MyDriver : public OpenGLViewer
{
    std::vector<OpenGLTriangleMesh *> mesh_object_array;
    OpenGLBgEffect *bgEffect = nullptr;
    OpenGLSkybox *skybox = nullptr;
    // Irregular offsets along, across and behind the school center.
    const std::vector<Vector3f> swarmOffsets = {
        {0,0,0}, {0.94f,-1.19f,-1.24f}, {-1.37f,0.85f,-1.13f},
        {1.23f,0.54f,-1.16f}, {-0.87f,-0.45f,1.46f}, {0.24f,1.5f,1.08f},
        {-1.94f,-1.01f,-0.53f}, {1.36f,-0.81f,0.85f}, {-1.92f,0.93f,0.78f},
        {2.26f,0.63f,0.26f}
    };
    std::vector<OpenGLTriangleMesh*> jellies;
    std::vector<JellyGlow*> glows;
    clock_t startTime;
    struct Boid {
        Vector3f pos;
        Vector3f vel;
        float scale;
        int school;
        OpenGLTriangleMesh* mesh;
    };
    std::vector<Boid> boids;
    std::vector<Vector3f> schoolGoals;
    float lastTime = 0.f;

public:
    virtual void Initialize()
    {
        draw_axes = false;
        startTime = clock();
        OpenGLViewer::Initialize();
    }

    virtual void Initialize_Data()
    {
        //// Load all the shaders you need for the scene 
        //// In the function call of Add_Shader_From_File(), we specify three names: 
        //// (1) vertex shader file name
        //// (2) fragment shader file name
        //// (3) shader name used in the shader library
        //// When we bind a shader to an object, we implement it as follows:
        //// object->Add_Shader_Program(OpenGLShaderLibrary::Get_Shader("shader_name"));
        //// Here "shader_name" needs to be one of the shader names you created previously with Add_Shader_From_File()

        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/basic.vert", "shaders/basic.frag", "basic");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/basic.vert", "shaders/environment.frag", "environment");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/stars.vert", "shaders/stars.frag", "stars");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/ocean.vert", "shaders/ocean.frag", "ocean");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/basic.vert", "shaders/alphablend.frag", "blend");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/billboard.vert", "shaders/alphablend.frag", "billboard");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/terrain.vert", "shaders/terrain.frag", "terrain");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/skybox.vert", "shaders/skybox.frag", "skybox");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/fish.vert", "shaders/fish.frag", "fish");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/jellyfish.vert", "shaders/jellyfish.frag", "jellyfish");
        OpenGLShaderLibrary::Instance()->Add_Shader_From_File("shaders/billboard.vert", "shaders/jelly_glow.frag", "jelly_glow");

        //// Load all the textures you need for the scene
        //// In the function call of Add_Shader_From_File(), we specify two names:
        //// (1) the texture's file name
        //// (2) the texture used in the texture library
        //// When we bind a texture to an object, we implement it as follows:
        //// object->Add_Texture("tex_sampler", OpenGLTextureLibrary::Get_Texture("tex_name"));
        //// Here "tex_sampler" is the name of the texture sampler2D you used in your shader, and
        //// "tex_name" needs to be one of the texture names you created previously with Add_Texture_From_File()

        
        //// Add all the lights you need for the scene (no more than 4 lights)
        //// The four parameters are position, ambient, diffuse, and specular.
        //// The lights you declared here will be synchronized to all shaders in uniform lights.
        //// You may access these lights using lt[0].pos, lt[1].amb, lt[1].dif, etc.
        //// You can also create your own lights by directly declaring them in a shader without using Add_Light().
        //// Here we declared three default lights for you. Feel free to add/delete/change them at your will.

        opengl_window->Add_Light(Vector3f(0, 8, 2), Vector3f(0.08, 0.12, 0.15), Vector3f(0.75, 0.9, 0.95), Vector3f(0.5, 0.6, 0.6)); 
        opengl_window->Add_Light(Vector3f(-5, 2, 4), Vector3f(0.02, 0.05, 0.08), Vector3f(0.2, 0.4, 0.55), Vector3f(0.1, 0.2, 0.25));
        opengl_window->Add_Light(Vector3f(-5, 2, -4), Vector3f(0.02, 0.05, 0.08), Vector3f(0.15, 0.3, 0.45), Vector3f(0.1, 0.2, 0.2));

        //// Add the background / environment
        //// Here we provide you with four default options to create the background of your scene:
        //// (1) Gradient color (like A1 and A2; if you want a simple background, use this one)
        //// (2) Programmable Canvas (like A7 and A8; if you consider implementing noise or particles for the background, use this one)
        //// (3) Sky box (cubemap; if you want to load six background images for a skybox, use this one)
        //// (4) Sky sphere (if you want to implement a sky sphere, enlarge the size of the sphere to make it colver the entire scene and update its shaders for texture colors)
        //// By default, Option (2) (Buzz stars) is turned on, and all the other three are commented out.
        
        //// Background Option (1): Gradient color
        /*
        {
            auto bg = Add_Interactive_Object<OpenGLBackground>();
            bg->Set_Color(OpenGLColor(0.1f, 0.1f, 0.1f, 1.f), OpenGLColor(0.3f, 0.1f, .1f, 1.f));
            bg->Initialize();
        }
        */

        //// Background Option (2): Programmable Canvas
        //// By default, we load a GT buzz + a number of stars
        {
            bgEffect = Add_Interactive_Object<OpenGLBgEffect>();
            bgEffect->Add_Shader_Program(OpenGLShaderLibrary::Get_Shader("ocean"));
            bgEffect->Initialize();
        }
        
        //// Background Option (3): Sky box
        //// Here we provide a default implementation of a sky box; customize it for your own sky box
        /*
        {
            // from https://www.humus.name/index.php?page=Textures
            const std::vector<std::string> cubemap_files{
                "cubemap/posx.jpg",     //// + X
                "cubemap/negx.jpg",     //// - X
                "cubemap/posy.jpg",     //// + Y
                "cubemap/negy.jpg",     //// - Y
                "cubemap/posz.jpg",     //// + Z
                "cubemap/negz.jpg",     //// - Z 
            };
            OpenGLTextureLibrary::Instance()->Add_CubeMap_From_Files(cubemap_files, "cube_map");

            skybox = Add_Interactive_Object<OpenGLSkybox>();
            skybox->Add_Shader_Program(OpenGLShaderLibrary::Get_Shader("skybox"));
            skybox->Initialize();
        }
        */

        //seafloor?
        //fish and schools
        //// Schools of fish (boids)
        Add_Schools(3, 25);
        auto jellyfish = Add_Obj_Mesh_Object("obj/jellyfish.obj");
        if (jellyfish) {
            // Fit any upright OBJ to the local coordinates used by the bell and tentacle shader.
            auto& vertices = jellyfish->mesh.Vertices();
            Vector3 low = vertices.front(), high = low;
            for (const auto& v : vertices) {
                low = low.cwiseMin(v);
                high = high.cwiseMax(v);
            }
            Vector3 base = (low + high) * 0.5f;
            base.y() = low.y();
            const auto height = high.y() - low.y();
            if (height > 0) {
                for (auto& v : vertices)
                    v = (v - base) * (0.4f / height);
            }
            for (size_t i = 0; i < swarmOffsets.size(); ++i) {
                auto body = i == 0 ? jellyfish : Add_Tri_Mesh_Object(vertices, jellyfish->mesh.Elements());
                body->Add_Shader_Program(OpenGLShaderLibrary::Get_Shader("jellyfish"));
                jellies.push_back(body);
            }
            for (size_t i = 0; i < jellies.size(); ++i) {
                auto glow = Add_Interactive_Object<JellyGlow>();
                glow->mesh.Vertices() = {Vector3(-1,-1,0), Vector3(1,-1,0), Vector3(1,1,0), Vector3(-1,1,0)};
                glow->mesh.Elements() = {Vector3i(0,1,2), Vector3i(0,2,3)};
                glow->Add_Shader_Program(OpenGLShaderLibrary::Get_Shader("jelly_glow"));
                Set_Polygon_Mode(glow, PolygonMode::Fill);
                Set_Shading_Mode(glow, ShadingMode::None);
                glow->Set_Data_Refreshed();
                glow->Initialize();
                glows.push_back(glow);
            }
            Update_Jellyfish(0.f);
        }


        //// This for-loop updates the rendering model for each object on the list
        for (auto &mesh_obj : mesh_object_array){
            Set_Polygon_Mode(mesh_obj, PolygonMode::Fill);
            Set_Shading_Mode(mesh_obj, ShadingMode::TexAlpha);
            mesh_obj->Set_Data_Refreshed();
            mesh_obj->Initialize();
        }
        Toggle_Play();
    }

    //// add mesh object by reading an .obj file
    OpenGLTriangleMesh *Add_Obj_Mesh_Object(std::string obj_file_name)
    {
        Array<std::shared_ptr<TriangleMesh<3>>> meshes;
        Obj::Read_From_Obj_File(obj_file_name, meshes);
        if (meshes.empty() || meshes[0]->Vertices().empty()) {
            std::cerr << "Could not load " << obj_file_name << std::endl;
            return nullptr;
        }
        auto mesh_obj = Add_Interactive_Object<OpenGLTriangleMesh>();
        mesh_obj->mesh = *meshes[0];
        // The OBJ uses separate indices. Regenerate per-vertex data for the indexed mesh.
        mesh_obj->mesh.Normals().clear();
        mesh_obj->mesh.Uvs().clear();
        std::cout << "load tri_mesh from obj file, #vtx: " << mesh_obj->mesh.Vertices().size() << ", #ele: " << mesh_obj->mesh.Elements().size() << std::endl;

        mesh_object_array.push_back(mesh_obj);
        return mesh_obj;
    }

    //// add mesh object by reading an array of vertices and an array of elements
    OpenGLTriangleMesh* Add_Tri_Mesh_Object(const std::vector<Vector3>& vertices, const std::vector<Vector3i>& elements)
    {
        auto obj = Add_Interactive_Object<OpenGLTriangleMesh>();
        mesh_object_array.push_back(obj);
        // set up vertices and elements
        obj->mesh.Vertices() = vertices;
        obj->mesh.Elements() = elements;

        return obj;
    }

        //// Build a low-poly fish procedurally. Nose points +x, total length ~1.
    OpenGLTriangleMesh* Add_Fish_Object()
    {
        constexpr double pi = 3.141592653589793;
        std::vector<Vector3> vertices;
        std::vector<Vector3i> elements;

        const int rings = 10;
        const int segs = 8;

        //// Nose tip (index 0)
        vertices.push_back(Vector3(0.5, 0, 0));

        //// Body rings: t goes 0 (nose) -> 1 (tail base), x goes 0.5 -> -0.3
        for (int i = 1; i <= rings; i++) {
            double t = (double)i / rings;
            double x = 0.5 - 0.8 * t;
            double profile = sin(pi * pow(t, 0.6));
            double h = 0.18 * profile + 0.02;
            double w = 0.07 * profile + 0.01;
            for (int j = 0; j < segs; j++) {
                double a = 2.0 * pi * j / segs;
                vertices.push_back(Vector3(x, h * sin(a), w * cos(a)));
            }
        }

        //// Index of vertex j on ring i (rings numbered 1..rings)
        auto ring = [&](int i, int j) { return 1 + (i - 1) * segs + (j % segs); };

        //// Nose cone
        for (int j = 0; j < segs; j++)
            elements.push_back(Vector3i(0, ring(1, j), ring(1, j + 1)));

        //// Body: two triangles between each pair of neighboring rings
        for (int i = 1; i < rings; i++) {
            for (int j = 0; j < segs; j++) {
                int a = ring(i, j), b = ring(i, j + 1);
                int c = ring(i + 1, j), d = ring(i + 1, j + 1);
                elements.push_back(Vector3i(a, c, b));
                elements.push_back(Vector3i(b, c, d));
            }
        }

        //// Close the tail end of the body
        int tailCenter = (int)vertices.size();
        vertices.push_back(Vector3(-0.3, 0, 0));
        for (int j = 0; j < segs; j++)
            elements.push_back(Vector3i(ring(rings, j), tailCenter, ring(rings, j + 1)));

        //// Forked tail fin (flat, in the z = 0 plane)
        int tb = (int)vertices.size();
        vertices.push_back(Vector3(-0.28,  0.03, 0));
        vertices.push_back(Vector3(-0.28, -0.03, 0));
        vertices.push_back(Vector3(-0.55,  0.22, 0));
        vertices.push_back(Vector3(-0.55, -0.22, 0));
        vertices.push_back(Vector3(-0.44,  0.0,  0));
        elements.push_back(Vector3i(tb + 0, tb + 2, tb + 4));
        elements.push_back(Vector3i(tb + 0, tb + 4, tb + 1));
        elements.push_back(Vector3i(tb + 1, tb + 4, tb + 3));

        //// Dorsal fin
        int df = (int)vertices.size();
        vertices.push_back(Vector3( 0.20, 0.17, 0));
        vertices.push_back(Vector3(-0.10, 0.09, 0));
        vertices.push_back(Vector3(-0.05, 0.32, 0));
        elements.push_back(Vector3i(df, df + 1, df + 2));

        return Add_Tri_Mesh_Object(vertices, elements);
    }

        //// Create the fish and give each one a random start near its school's center
    void Add_Schools(int numSchools, int fishPerSchool)
    {
        std::mt19937 rng(7);
        std::uniform_real_distribution<float> U(-1.f, 1.f);
        std::vector<Vector3f> colors = {
            Vector3f(0.55f, 0.65f, 0.70f),   // silver-blue
            Vector3f(0.70f, 0.60f, 0.35f),   // yellow-ish
            Vector3f(0.40f, 0.55f, 0.75f)    // blue
        };

        for (int s = 0; s < numSchools; s++) {
            Vector3f center(U(rng) * 4.f, U(rng) * 1.5f, -3.f + U(rng) * 3.f);
            schoolGoals.push_back(center);

            for (int i = 0; i < fishPerSchool; i++) {
                Boid b;
                b.pos = center + Vector3f(U(rng), U(rng) * 0.5f, U(rng));
                b.vel = Vector3f(0.8f, 0.f, 0.f) + Vector3f(U(rng), U(rng) * 0.2f, U(rng)) * 0.3f;
                b.scale = 0.25f + 0.03f * U(rng);   // slight size variation
                b.school = s;
                b.mesh = Add_Fish_Object();

                Vector3f c = colors[s % colors.size()];
                b.mesh->Set_Ka(c * 0.5f);
                b.mesh->Set_Kd(c);
                b.mesh->Set_Ks(Vector3f(0.6f, 0.6f, 0.6f));
                b.mesh->Set_Shininess(48);
                b.mesh->Add_Shader_Program(OpenGLShaderLibrary::Get_Shader("fish"));

                boids.push_back(b);
            }
        }
        Update_Fish_Matrices();
    }

    //// One simulation step of the boids
    void Update_Boids(float dt)
    {
        const float neighborRadius = 1.2f;
        const float separationRadius = 0.75f;
        const float wSep = 2.5f, wAli = 1.0f, wCoh = 0.9f;
        const float wGoal = 0.25f, wBounds = 2.0f;
        const float minSpeed = 0.6f, maxSpeed = 1.4f;
        const Vector3f boxMin(-7.f, -2.5f, -8.f), boxMax(7.f, 2.5f, 2.f);

        //// Each school's goal loops slowly through the scene
        for (int s = 0; s < (int)schoolGoals.size(); s++) {
            float ph = s * 2.1f;
            schoolGoals[s] = Vector3f(5.f * sin(0.15f * lastTime + ph),
                                      1.2f * sin(0.23f * lastTime + ph * 1.3f),
                                      -3.f + 4.f * cos(0.15f * lastTime + ph));
        }

        //// Compute every acceleration first, then move everyone at once
        std::vector<Vector3f> accel(boids.size(), Vector3f::Zero());

        for (int i = 0; i < (int)boids.size(); i++) {
            const Boid& b = boids[i];
            Vector3f sep = Vector3f::Zero();
            Vector3f ali = Vector3f::Zero();
            Vector3f coh = Vector3f::Zero();
            int count = 0;

            for (int j = 0; j < (int)boids.size(); j++) {
                if (j == i || boids[j].school != b.school) continue;
                Vector3f d = boids[j].pos - b.pos;
                float dist = d.norm();
                if (dist < neighborRadius) {
                    ali += boids[j].vel;
                    coh += boids[j].pos;
                    count++;
                    if (dist < separationRadius && dist > 1e-4f)
                        sep -= d / (dist * dist);   // stronger when closer
                }
            }

            Vector3f a = wSep * sep;
            if (count > 0) {
                ali = ali / (float)count - b.vel;   // steer toward average heading
                coh = coh / (float)count - b.pos;   // steer toward local center
                a += wAli * ali + wCoh * coh;
            }

            //// Follow the school's goal
            a += wGoal * (schoolGoals[b.school] - b.pos);

            //// Push back inside the box
            for (int k = 0; k < 3; k++) {
                if (b.pos(k) < boxMin(k)) a(k) += wBounds * (boxMin(k) - b.pos(k));
                if (b.pos(k) > boxMax(k)) a(k) += wBounds * (boxMax(k) - b.pos(k));
            }

            accel[i] = a;
        }

        //// Integrate
        for (int i = 0; i < (int)boids.size(); i++) {
            Boid& b = boids[i];
            b.vel += accel[i] * dt;
            b.vel.y() *= (1.f - 1.5f * dt);   // keep fish mostly level

            float speed = b.vel.norm();
            if (speed > maxSpeed) b.vel *= maxSpeed / speed;
            else if (speed < minSpeed) b.vel *= minSpeed / std::max(speed, 1e-4f);

            b.pos += b.vel * dt;
        }
    }

    //// Point each fish along its velocity and place it at its position
    void Update_Fish_Matrices()
    {
        for (auto& b : boids) {
            Vector3f f = b.vel.normalized();                          // forward (nose = +x)
            Vector3f z = f.cross(Vector3f(0.f, 1.f, 0.f)).normalized(); // side
            Vector3f y = z.cross(f);                                  // up
            float s = b.scale;

            Matrix4f m;
            m << f.x() * s, y.x() * s, z.x() * s, b.pos.x(),
                 f.y() * s, y.y() * s, z.y() * s, b.pos.y(),
                 f.z() * s, y.z() * s, z.z() * s, b.pos.z(),
                 0.f,       0.f,       0.f,       1.f;
            b.mesh->Set_Model_Matrix(m);
        }
    }

    void Update_Jellyfish(float now)
    {
        // One 28-second orbit. Positive sine brings the ascending swarm forward.
        const Vector3f rise(4.4f, 2.45f, 0.f);
        const Vector3f towardCamera(0.f, 0.f, 5.f);
        const Vector3f side = rise.cross(towardCamera).normalized();
        const Vector3f along = rise.normalized();
        // Roll and expand together. Rotation preserves the initial 1.64+
        // spacing, and individual sway removes at most 0.20 (diameter <= 1.36).
        auto positionAt = [&](const Vector3f& offset, float time) -> Vector3f {
            const float phase = time * (6.2831853f / 28.f);
            const Vector3f center = -rise * std::cos(phase) + towardCamera * (std::sin(phase) - 1.f);
            const float roll = 0.16f*time + 0.22f*std::sin(0.39f*time);
            const float c = std::cos(roll), s = std::sin(roll);
            const float spread = 1.07f + 0.07f*std::sin(0.65f*time);
            const float wave = 0.10f*std::sin(0.85f*time - offset.x() + offset.z());
            return center + spread * (along * offset.x()
                + side * (c*offset.y() - s*offset.z())
                + Vector3f(0.f, 0.f, s*offset.y() + c*offset.z())) + side * wave;
        };
        for (size_t i = 0; i < jellies.size(); ++i) {
            auto* jelly = jellies[i];
            const auto& offset = swarmOffsets[i];
            // Let contractions travel from the front of the cluster to the back.
            const float pulseTime = now + 0.38f*offset.x() + 0.12f*offset.z();
            jelly->setTime(pulseTime);
            const float targetHeight = 1.05f - 0.05f * std::abs(offset.x());
            const float scale = targetHeight / 0.4f;
            Matrix4f m = Matrix4f::Identity();
            const Vector3f center = positionAt(offset, now);
            const Vector3f velocity = positionAt(offset, now + 0.05f) - positionAt(offset, now - 0.05f);
            const Vector3f forward = velocity.normalized();
            const Vector3f back = side.cross(forward).normalized();
            m.block<3,1>(0,0) = scale * forward.cross(back);
            m.block<3,1>(0,1) = scale * forward;
            m.block<3,1>(0,2) = scale * back;
            m.block<3,1>(0,3) = center - 0.2f * scale * forward;
            jelly->Set_Model_Matrix(m);
            Matrix4f glow = Matrix4f::Identity();
            glow.block<3,3>(0,0) *= targetHeight * (0.95f + 0.06f * std::sin(2.4f*pulseTime));
            glow.block<3,1>(0,3) = center + 0.28f * targetHeight * forward;
            glows[i]->Set_Model_Matrix(glow);
        }
    }

    //// Go to next frame
    virtual void Toggle_Next_Frame()
    {
        float now = GLfloat(clock() - startTime) / CLOCKS_PER_SEC;
        float dt = std::min(now - lastTime, 0.05f);   // cap the step if a frame lags
        lastTime = now;
        Update_Boids(dt);
        Update_Fish_Matrices();
        for (auto &mesh_obj : mesh_object_array)
            mesh_obj->setTime(now);
        Update_Jellyfish(now);

        if (bgEffect){
            bgEffect->setResolution((float)Win_Width(), (float)Win_Height());
            bgEffect->setTime(GLfloat(clock() - startTime) / CLOCKS_PER_SEC);
            bgEffect->setFrame(frame++);
        }

        if (skybox){
            skybox->setTime(GLfloat(clock() - startTime) / CLOCKS_PER_SEC);
        }   

        OpenGLViewer::Toggle_Next_Frame();
    }

    virtual void Run()
    {
        OpenGLViewer::Run();
    }
};

int main(int argc, char *argv[])
{
    MyDriver driver;
    driver.Initialize();
    driver.Run();
}

#endif
