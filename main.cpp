#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "camera.h"
#include "shader.h"
#include "model.h"
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

Camera camera(glm::vec3(-3.2f, 1.6f, 3.2f)); 
bool isMousePressed = false;

//time calculation
float deltaTime = 0.0f, lastFrame = 0.0f;
float lastX = 400.0f, lastY = 300.0f;
glm::vec3 eye;
glm::vec3 target;
glm::vec3 up;
int object_active = -1;
float object_start_time = 0;
float cam_t;
std::vector<glm::vec3> obj_pos;
std::vector<float> obj_range;
std::vector<float> obj_angle;
std::vector<glm::vec3> obj_eye;
std::vector<glm::vec3> obj_target;
std::vector<float> obj_t;
int view_mode = 1;
int scene = 1;
float fan_angle = 0;
bool horror = false;
std::vector<int> btn;
std::vector<int> btn_on;
ma_engine engine;
ma_sound music;
bool sound_ok = false;
float walking_time = 0;


void playsfx(const char* file){
    if(sound_ok){
        ma_engine_play_sound(&engine,file,NULL);
    }
}

//Camera movement
void processInput(GLFWwindow* window)
{
    if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    
    if(object_active != -1) return;

    if(glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD, deltaTime);
    if(glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, deltaTime);
    if(glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT, deltaTime);
    if(glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT, deltaTime);
    if(glfwGetKey(window,GLFW_KEY_UP) == GLFW_PRESS) camera.ProcessArrowMovement(0.0f,300.0f * deltaTime);
    if(glfwGetKey(window,GLFW_KEY_DOWN) == GLFW_PRESS) camera.ProcessArrowMovement(0.0f,-300.0f * deltaTime);
    if(glfwGetKey(window,GLFW_KEY_RIGHT) == GLFW_PRESS) camera.ProcessArrowMovement(300.0f * deltaTime,0.0f);
    if(glfwGetKey(window,GLFW_KEY_LEFT) == GLFW_PRESS) camera.ProcessArrowMovement(-300.0f * deltaTime,0.0f);
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && object_active == -1){
        double x;
        double y;
        int ww;
        int wh;
        glfwGetCursorPos(window, &x, &y);
        glfwGetWindowSize(window,&ww,&wh);
        x = (x*800)/ww;
        y = 600 - ((600*y)/wh);
        for(int i = 0;i<4;i++){
            if(x>=160 + 160*i - 75 && x<= 160 + 160*i + 75 && y>=535 && y<=585){    
                if(i == 3){
                    if(view_mode == 1){
                        view_mode = 0;
                    }else{
                        view_mode = 1;
                    }
                }else{
                    view_mode = i+2;
                }
                playsfx("models/sounds/click.wav");
            }
        }
    }
}

// void cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
// {
//     float x = (float)xpos, y = (float)ypos;
//     camera.ProcessMouseMovement(x - lastX, lastY - y);
//     lastX = x;
//     lastY = y;
// }

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll((float)yoffset);
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods){
    if(key == GLFW_KEY_4 && action == GLFW_PRESS && object_active == -1){
        if(view_mode == 1){
            view_mode = 0;
        }else{
            view_mode = 1;
        }
        playsfx("models/sounds/click.wav");
    }
    if(key == GLFW_KEY_1 && action == GLFW_PRESS && object_active == -1){
        view_mode = 2;//top view
        playsfx("models/sounds/click.wav");
    }
    if(key == GLFW_KEY_2 && action == GLFW_PRESS && object_active == -1){
        view_mode = 3;//front view
        playsfx("models/sounds/click.wav");
    }
    if(key == GLFW_KEY_3 && action == GLFW_PRESS && object_active == -1){
        view_mode = 4;//side view
        playsfx("models/sounds/click.wav");
    }

    if(key == GLFW_KEY_E && action == GLFW_PRESS){
        glm::vec3 front = camera.Front;
        front.y = 0;
        int best = -1;
        float best_dot = -2;
        for(int i = 0;i<obj_pos.size();i++){
            glm::vec3 toObject = obj_pos.at(i) - camera.Position;
            toObject.y = 0;
            float length = glm::length(toObject);
            float angle_between_front_toObject = glm::dot(glm::normalize(front),glm::normalize(toObject));
            if(object_active == -1 && length<=obj_range[i] && angle_between_front_toObject >= cos(glm::radians(obj_angle[i]))){
                if(angle_between_front_toObject > best_dot){
                    best_dot = angle_between_front_toObject;
                    best = i;
                }
            }
        }
        if(object_active == -1){
            object_active = best;
            object_start_time = glfwGetTime();
        }
        if(best!=-1){
            playsfx("models/sounds/interact.wav");
        }
    }

    if(key == GLFW_KEY_R && action == GLFW_PRESS && object_active == -1){
        if(scene == 1){
            scene = 2;
            camera.Position = glm::vec3(0.5, 1.6, 1.8);
        }else{
            scene = 1;
            camera.Position = glm::vec3(-3.2, 1.6, 3.2);
        }
        playsfx("models/sounds/whoosh.wav");
    }

    if(key == GLFW_KEY_H && action == GLFW_PRESS){
        horror = !horror;
        if(horror == true){
            playsfx("models/sounds/stinger.wav");
        }
    }
}

void add_object(glm::vec3 pos, float range, float angle, glm::vec3 eye_pos, glm::vec3 target_pos){
    int i = obj_t.size();
    obj_pos.push_back(pos);
    obj_range.push_back(range);
    obj_angle.push_back(angle);
    obj_eye.push_back(eye_pos);
    obj_target.push_back(target_pos);
    obj_t.push_back(!horror?0.0f:0.5 - 0.5*cos(0.8*glfwGetTime()+1.5*i));
}

void clear(){
    obj_pos.clear();
    obj_range.clear();
    obj_angle.clear();
    obj_eye.clear();
    obj_target.clear();
    obj_t.clear();
}

int main() {
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    const int screenW = 800, screenH = 600;
    GLFWwindow* window = glfwCreateWindow(screenW, screenH, "Model Loading", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    // glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window,key_callback);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD\n";
        return -1;
    }

    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);
    glViewport(0, 0, fbW, fbH);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glfwSwapInterval(1);

    //Added to shader classes how a model should look
    Shader ourShader("model.vert", "model.frag");
    //you can load any model type, just ensure you set it up as a model
    Model sofa("models/sofa/Sofa_01_1k.fbx"); // swap for your own model's path
    Model room("models/room/room.obj");
    Model room2("models/kitchen/kitchen.obj");  
    Model rockingchair("models/rockingchair/Rockingchair_01_1k.fbx");
    Model tv("models/TV/Television_01_1k.fbx");
    Model vintage_oil_lamp("models/vintage_oil_lamp/vintage_oil_lamp_1k.fbx");
    Model vintage_clock("models/vintage_clock/vintage_grandfather_clock_01_1k.fbx");
    Model gothic_table("models/gothic_coffe_table/gothic_coffee_table_1k.fbx");
    Model wooden_shelf("models/wooden_shelf/wooden_bookshelf_worn_1k.fbx");
    Model mirror("models/mirror/ornate_mirror_01_1k.fbx");
    Model detective("models/detective/detective_walk.obj");
    Model electric_stove("models/electric_stove/electric_stove.obj");
    Model wooden_cabinet("models/painted_wooden_cabinet/painted_wooden_cabinet.obj");
    Model brass_pot("models/brass_pot_01/brass_pot_01.obj");
    Model dining_table("models/dining_table/dining_table_1k.fbx");
    Model dining_chair("models/dining_chair_02/dining_chair_02_1k.fbx");
    Model electric_kettle("models/vintage_electric_kettle/vintage_electric_kettle_1k.fbx");
    Model microwave("models/vintage_microwave/vintage_microwave_1k.fbx");
    Model fan("models/ceiling_fan/ceiling_fan_1k.fbx");
    Model brass_candleholders("models/brass_candleholders/brass_candleholders_1k.fbx");

    for(int i = 0;i<4;i++){
        std::string s;
        if(i==0){
            s = "top";
        }else if(i == 1){
            s = "front";
        }else if(i == 2){
            s = "side";
        }else{
            s = "player";
        }
        btn.push_back(TextureFromFile(("btn_"+s+".png").c_str(),"models/buttons"));
        btn_on.push_back(TextureFromFile(("btn_" + s + "_on.png").c_str(),"models/buttons"));
    }

    float squareVertices[] = {
        //pos               //normal  //uv  
        -0.5f,-0.5f,0.0f,  0,0,1,     0,1,
        0.5f,-0.5f,0.0f,   0,0,1,     1,1,
        0.5f, 0.5f,0.0f,   0,0,1,     1,0,
        -0.5f, 0.5f,0.0f,  0,0,1,     0,0
    };

    unsigned int squareindices[] = {
        0, 1, 2,
        2, 3, 0
    };

    unsigned int vao_square;
    GLuint square_VBO;
    unsigned int ibo;

    glGenVertexArrays(1, &vao_square); // VAO remembers HOW to read the buffer
    glGenBuffers(1, &square_VBO);      // VBO is the raw vertex bytes stored on the GPU
    glGenBuffers(1, &ibo);    // IBO is the raw index bytes stored on the GPU

    glBindVertexArray(vao_square);
    glBindBuffer(GL_ARRAY_BUFFER, square_VBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(squareVertices), squareVertices, GL_STATIC_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(squareindices), squareindices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);   // vertex attributes are DISABLED by default
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);   // vertex attributes are DISABLED by default 
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6*sizeof(float)));
    glEnableVertexAttribArray(2);   // vertex attributes are DISABLED by default
    
    glBindVertexArray(0);

    add_object(glm::vec3(-5.1, 0, -4.85), 2.0f, 35.0f, glm::vec3(-4.7, 0.65, -3.75), glm::vec3(-5.1, 0.4, -4.85)); // 0 = lamp
    add_object(glm::vec3(-5.56, 0, -4.36),2.0f,30.0f,glm::vec3(-5.56, 0.9, -2.86),glm::vec3(-5.56, 0.5, -4.36));//1 = chair
    add_object(glm::vec3(-0.81, 0, -2.2),2.0f,35.0f,glm::vec3(-4.6, 1.6, -2.2),glm::vec3(-0.81, 2.1, -2.2));//2 = shelf
    add_object(glm::vec3(-0.51, 0, -1.25),2.0f,30.0f,glm::vec3(-1.65, 1.64, -1.25),glm::vec3(-0.51, 1.64, -1.25));//3 = mirror
    add_object(glm::vec3(-3.64, 0.448, -3.5),0.0f,0.0f,glm::vec3(0,0,0),glm::vec3(0,0,0));//4 = tv
    add_object(glm::vec3(-3.64, 0.448, -3.5),0.0f,0.0f,glm::vec3(0,0,0),glm::vec3(0,0,0));//5 = clock

    
    sound_ok = ma_engine_init(NULL,&engine) == MA_SUCCESS;
    if(sound_ok && ma_sound_init_from_file(&engine,"models/sounds/ambience.wav",0,NULL,NULL,&music) == MA_SUCCESS){
        ma_sound_set_looping(&music,MA_TRUE);
        ma_sound_start(&music);
    }
    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glm::vec3 old_pos = camera.Position;

        processInput(window);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ourShader.use();
        glm::mat4 projection;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        float aspect = (fbH > 0) ? (float)fbW / (float)fbH : 1.0f;
        float flicker = 0.8f + 0.1*sin(10.0f * currentFrame) + 0.1*sin(23.0f*currentFrame);
        float flash = 1.0f;
        if(horror){
            if(sin(7*currentFrame) + sin(11.3*currentFrame) > 1.4){
                flash = 0;
            }else{
                flash = 0.5;
            }
        }
        glm::vec3 shake = horror?glm::vec3(0.03*sin(31*currentFrame),0.03*sin(47*currentFrame),0.03*sin(37*currentFrame)):glm::vec3(0,0,0);
        ourShader.setVec3("viewPos", camera.Position);
        ourShader.setFloat("material.shininess", 32.0f);

        // directional light
        ourShader.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
        ourShader.setVec3("dirLight.ambient", 0.05f, 0.05f, 0.05f);
        ourShader.setVec3("dirLight.diffuse", 0.04f, 0.04f, 0.04f);
        ourShader.setVec3("dirLight.specular", 0.05f, 0.05f, 0.05f);
        // point light 1
        ourShader.setVec3("pointLights[0].position", scene ==1? glm::vec3(-5.1, 0.5, -4.85):glm::vec3(1.5, 1.6, -0.8));
        ourShader.setVec3("pointLights[0].ambient", 0.05f, 0.03f, 0.01f);
        ourShader.setVec3("pointLights[0].diffuse", (horror?glm::vec3(1.0, 0.05, 0.02):glm::vec3(1.0f, 0.6f, 0.2f)) * flicker * (scene == 1 ?(1+2*obj_t[0]):1+2*obj_t[3]));
        ourShader.setVec3("pointLights[0].specular", (horror?glm::vec3(1.0, 0.05, 0.02):glm::vec3(1.0f, 0.6f, 0.2f)) * flicker * (scene == 1 ?(1+2*obj_t[0]):1+2*obj_t[3]));
        ourShader.setFloat("pointLights[0].constant", 1.0f);
        ourShader.setFloat("pointLights[0].linear", 0.09f);
        ourShader.setFloat("pointLights[0].quadratic", 0.032f);
        // spotLight (on the camera)
        ourShader.setVec3("spotLight.position", camera.Position + 0.4f*camera.Front);
        ourShader.setVec3("spotLight.direction", camera.Front + 3.0f*shake);
        ourShader.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
        ourShader.setVec3("spotLight.diffuse", glm::vec3(1.0f, 1.0f, 1.0f) * flash);
        ourShader.setVec3("spotLight.specular", glm::vec3(1.0f, 1.0f, 1.0f) * flash);
        ourShader.setFloat("spotLight.constant", 1.0f);
        ourShader.setFloat("spotLight.linear", 0.09f);
        ourShader.setFloat("spotLight.quadratic", 0.032f);
        ourShader.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
        ourShader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(15.0f)));

        //to move the model weee
        glm::mat4 model = glm::mat4(1.0f);
        if(scene == 1){
            clear();
            add_object(glm::vec3(-5.1, 0, -4.85), 2.0f, 35.0f, glm::vec3(-4.7, 0.65, -3.75), glm::vec3(-5.1, 0.4, -4.85)); // 0 = lamp
            add_object(glm::vec3(-5.56, 0, -4.36),2.0f,30.0f,glm::vec3(-5.56, 0.9, -2.86),glm::vec3(-5.56, 0.5, -4.36));//1 = chair
            add_object(glm::vec3(-0.81, 0, -2.2),2.0f,35.0f,glm::vec3(-4.6, 1.6, -2.2),glm::vec3(-0.81, 2.1, -2.2));//2 = shelf
            add_object(glm::vec3(-0.51, 0, -1.25),2.0f,30.0f,glm::vec3(-1.65, 1.64, -1.25),glm::vec3(-0.51, 1.64, -1.25));//3 = mirror
            add_object(glm::vec3(-3.64, 0.448, -3.5),0.0f,0.0f,glm::vec3(0,0,0),glm::vec3(0,0,0));//4 = tv
            add_object(glm::vec3(-3.64, 0.448, -3.5),0.0f,0.0f,glm::vec3(0,0,0),glm::vec3(0,0,0));//5 = clock
            bool walls_boundary_check = camera.Position.x <= -5.8 || camera.Position.x >= -1.0 || camera.Position.z <= -4.9 || camera.Position.z >= 4.60;
            bool sofa_table_tv_boundary_check =  camera.Position.x >= -4.75 && camera.Position.x <=-2.55 && camera.Position.z >=-5.5 && camera.Position.z <= -2.6;
            bool chair_lamp_boundary_check =  camera.Position.x >= -6.5 && camera.Position.x <=-4.7 && camera.Position.z >=-5.5 && camera.Position.z <= -3.55;
            bool clock_boundary_check =  camera.Position.x >= -1.9 && camera.Position.x <=-0.7 && camera.Position.z >=-5.5 + obj_t[5]*1.5 && camera.Position.z <= -4.45 + obj_t[5]*1.5;
            bool bookshelf_boundary_check =  camera.Position.x >= -1.4 && camera.Position.x <=-0.2 && camera.Position.z >=-3.2 && camera.Position.z <= -1.2;

            if(walls_boundary_check || sofa_table_tv_boundary_check || chair_lamp_boundary_check || clock_boundary_check || bookshelf_boundary_check){
                camera.Position = old_pos;
            }
            if(view_mode == 1){
                eye = camera.Position - 2.5f * camera.Front + glm::vec3(0.0f, 0.5f, 0.0f);

                if(eye.x <= -6.2)
                    eye.x = -6.2;
                if(eye.x >= -0.6)
                    eye.x = -0.6;
                if(eye.z <= -5.1)
                    eye.z = -5.1;
                if(eye.z >= 4.80)
                    eye.z = 4.80;
                if(eye.y <= 0.2)
                    eye.y = 0.2;
                if(eye.y > 2.4)
                    eye.y = 2.4;
                
                up = glm::vec3(0.0f, 1.0f, 0.0f);
                target = camera.Position + camera.Front - glm::vec3(0,0.8,0);
                projection = glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f);
            }else if(view_mode == 0){
                eye = camera.Position;
                up = glm::vec3(0.0f, 1.0f, 0.0f);
                target = camera.Position + camera.Front;
                projection = glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f);
            }else if(view_mode == 2){  // top view
                eye = glm::vec3(-3.4, 6.0, -0.15);
                up = glm::vec3(0.0f,0.0f,-1.0f);
                target = eye + glm::vec3(0.0f,-1.0f,0.0f);
                float halfh = 5.3;
                float halfw = aspect*halfh;
                float near = 6.0 - 2.5;
                float far = 6.2;
                projection = glm::ortho(-halfw, halfw, -halfh, halfh, near, far);      
            }else if(view_mode == 3){  //front view
                eye = glm::vec3(-3.4, 1.9, 6.0);
                up = glm::vec3(0.0f,1.0f,0.0f);
                target = eye + glm::vec3(0.0f,0.0f,-1.0f);
                float halfh = 2.3;
                float halfw = aspect*halfh;
                float near = 6.0 - 4.8;
                float far = 11.3;
                projection = glm::ortho(-halfw, halfw, -halfh, halfh, near, far);
            }else if(view_mode == 4){ //side view
                eye = glm::vec3(-7.5, 1.9, -0.15);
                up = glm::vec3(0.0f,1.0f,0.0f);
                target = eye + glm::vec3(1.0f,0.0f,0.0f);
                float halfh = 3.9;
                float halfw = aspect*halfh;
                float near = 1.3;
                float far = 7.2;
                projection = glm::ortho(-halfw, halfw, -halfh, halfh, near, far);
            }

            if(object_active != -1){
                float elapsed = currentFrame - object_start_time;
                if(elapsed < 1){      
                    cam_t = elapsed;
                }else if(elapsed<2){
                    cam_t = 1;
                    obj_t[object_active] = elapsed - 1;
                }
                else if(elapsed < 4){
                    obj_t[object_active] = 1;
                    cam_t = 1;
                }else if(elapsed<5){
                    obj_t[object_active] = 5 - elapsed;
                    cam_t = 1;
                }
                else{
                    obj_t[object_active] = 0;
                    cam_t = 6 - elapsed;
                }
                eye = glm::mix(eye,obj_eye[object_active],cam_t);
                target = glm::mix(target,obj_target[object_active],cam_t);
                up = glm::mix(up,glm::vec3(0,1,0),cam_t);
                projection = glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f);

                if(elapsed > 6){
                    obj_t[object_active] = 0;
                    cam_t = 0;
                    object_active = -1;
                }
            }
            glm::mat4 view = glm::lookAt(eye, target + shake, up);
            ourShader.setMat4("projection", projection);
            ourShader.setMat4("view", view);


            model = glm::scale(model, glm::vec3(0.0254f));
            ourShader.setMat4("model",model);
            room.Draw(ourShader);
            //drawing the room

            model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(-3.64f, 0.0f, -4.81f)); 
            model = glm::scale(model, glm::vec3(1.0f));
            model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            ourShader.setMat4("model", model);
            sofa.Draw(ourShader);
            //drawing the sofa
            float rock = 8*sin(4*currentFrame)*obj_t[1];
            glm::mat4 rock_model = glm::mat4(1.0f);
            rock_model = glm::translate(rock_model,glm::vec3(-5.46, 0, -4.26));
            rock_model = glm::rotate(rock_model,glm::radians(rock),glm::vec3(1,0,-1));
            rock_model = glm::translate(rock_model,glm::vec3(5.46, 0, 4.26));
            model = glm::mat4(1.0f);
            model = glm::translate(model,glm::vec3(-5.6f, -0.10f, -4.4f));
            model = glm::rotate(model,glm::radians(45.0f),glm::vec3(0.0f,1.0f,0.0f));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1.0f,0.0f,0.0f));
            rock_model = rock_model * model;
            ourShader.setMat4("model",rock_model);
            rockingchair.Draw(ourShader);
            //drawing the rocking chair

            model = glm::mat4(1.0f);
            model = glm::translate(model,glm::vec3(-3.64, 0,-3.5));
            model = glm::scale(model,glm::vec3(0.8f));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1.0f,0.0f,0.0f));
            ourShader.setMat4("model",model);
            gothic_table.Draw(ourShader);
            //drawing the wooden table

            model = glm::mat4(1.0f);
            model = glm::translate(model,glm::vec3(-3.64, 0.448 + obj_t[4], -3.5));
            model = glm::rotate(model,glm::radians(180.0f),glm::vec3(0.0f,1.0f,0.0f));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1.0f,0.0f,0.0f));
            ourShader.setMat4("model",model);
            tv.Draw(ourShader);
            //drawing the tv

            model = glm::mat4(1.0f);
            model = glm::translate(model,glm::vec3(-5.1, 0, -4.85));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1.0f,0.0f,0.0f));
            glm::mat4 flam_model = glm::mat4(1.0f);
            flam_model = glm::translate(flam_model,glm::vec3(-5.1, 0.468, -4.85));
            flam_model = glm::scale(flam_model,glm::vec3(1.5,3.5*flicker*(1+obj_t[0]),1.5));
            flam_model = glm::translate(flam_model,glm::vec3(5.1, -0.468, 4.85));
            flam_model*=model;
            ourShader.setMat4("model",model);
            vintage_oil_lamp.meshes[1].Draw(ourShader);// drawing the body
            ourShader.setBool("glow",true);
            ourShader.setMat4("model",flam_model);
            vintage_oil_lamp.meshes[2].Draw(ourShader);//drawing the flame
            ourShader.setBool("glow",false);
            ourShader.setMat4("model", model);
            vintage_oil_lamp.meshes[0].Draw(ourShader);// drawing the glass
            //drawing oil lamp

            model = glm::mat4(1.0f);
            model = glm::translate(model,glm::vec3(-1.3, 0, -5.0 + obj_t[5]*1.5));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1.0f,0.0f,0.0f));
            ourShader.setMat4("model",model);
            vintage_clock.Draw(ourShader);
            //drawing vintage clock

            model = glm::mat4(1.0f);
            glm::mat4 move = glm::mat4(1.0f);
            move = glm::translate(move,glm::vec3(0,1.6*obj_t[2],0));
            model = glm::translate(model,glm::vec3(-0.81, 0, -2.2));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(0.0f,1.0f,0.0f));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1.0f,0.0f,0.0f));
            move = move * model;
            ourShader.setMat4("model",move);
            wooden_shelf.Draw(ourShader);
            //drawing wooden shelf

            model = glm::mat4(1.0f);
            model = glm::translate(model,glm::vec3(-0.51, 1.64, -1.25));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(0.0f,1.0f,0.0f));
            model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1.0f,0.0f,0.0f));
            ourShader.setMat4("model",model);
            ourShader.setFloat("redness",obj_t[3]);
            mirror.Draw(ourShader);
            ourShader.setFloat("redness",0.0);
            //drawing mirror
    }else{
        clear();
        add_object(glm::vec3(1.5, 0, -0.5), 2.0f, 35.0f, glm::vec3(1.5, 1.1, 1.0), glm::vec3(1.5, 2.1, -0.5)); // 0 = fan
        add_object(glm::vec3(0.64, 0, -0.5),2.0f,30.0f,glm::vec3(0.3, 1.5, 1.3),glm::vec3(0.25, 0.5, -0.5));//1 = chair
        add_object(glm::vec3(-0.6, 0, -2.1),2.0f,35.0f,glm::vec3(-0.6, 1.5, -1.1),glm::vec3(-0.6, 1.1, -2.1));//2 = kettle
        add_object(glm::vec3(1.5, 0, -0.8),1.6f,30.0f,glm::vec3(0.3, 1.55, -1.3),glm::vec3(1.5, 1.2, -0.8));//3 = candles
        add_object(glm::vec3(0, 0, 0),0.0f,0.0f,glm::vec3(0, 0, 0),glm::vec3(0, 0, 0));//4 = cabinet
        bool wall_boundary = camera.Position.x <= -2.13 || camera.Position.x >=1.87 || camera.Position.z <= -2.0 || camera.Position.z >= 2.0;
        bool cabinet_boundary = camera.Position.x >= -2.7 && camera.Position.x <= -0.7 && camera.Position.z >= -2.6 + obj_t[4]*2 && camera.Position.z <= -1.43 + obj_t[4]*2;
        bool stove_boundary =  camera.Position.x >= -1.15 && camera.Position.x <= -0.05 && camera.Position.z >= -2.6 && camera.Position.z <= -1.43;
        bool table_boundary = camera.Position.x >= 0.52 && camera.Position.x <= 2.51 && camera.Position.z >= -1.92 && camera.Position.z <= 0.93;
        bool chair_boundary = camera.Position.x >= 0.01 - 0.8 * obj_t[1] && camera.Position.x <= 1.19 - 0.8 * obj_t[1] && camera.Position.z >= -1.02 && camera.Position.z <= 0.02;
        if(wall_boundary || cabinet_boundary || table_boundary || chair_boundary || stove_boundary){
            camera.Position = old_pos;
        }
        if(view_mode == 1){
            eye = camera.Position - 2.5f * camera.Front + glm::vec3(0.0f, 0.5f, 0.0f);

            if(eye.x <= -2.53)
                eye.x = -2.53;
            if(eye.x >= 2.27)
                eye.x = 2.27;
            if(eye.z <= -2.4)
                eye.z = -2.4;
            if(eye.z >= 2.4)
                eye.z = 2.4;
            if(eye.y <= 0.2)
                eye.y = 0.2;
            if(eye.y > 2.34)
                eye.y = 2.34;
                
            up = glm::vec3(0.0f, 1.0f, 0.0f);
            target = camera.Position + camera.Front - glm::vec3(0,0.8,0);

            projection = glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f);
        }else if(view_mode == 0){
            eye = camera.Position;
            up = glm::vec3(0.0f, 1.0f, 0.0f);
            target = camera.Position + camera.Front;
            projection = glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f);
        }else if(view_mode == 2){  // top view
            eye = glm::vec3(-0.13, 6.0, 0);
            up = glm::vec3(0.0f,0.0f,-1.0f);
            target = eye + glm::vec3(0.0f,-1.0f,0.0f);
            float halfh = 2.7;
            float halfw = aspect*halfh;
            float near = 6.0 - 2.3;
            float far = 6.2;
            projection = glm::ortho(-halfw, halfw, -halfh, halfh, near, far);      
        }else if(view_mode == 3){  //front view
            eye = glm::vec3(-0.13, 1.22, 6.0);
            up = glm::vec3(0.0f,1.0f,0.0f);
            target = eye + glm::vec3(0.0f,0.0f,-1.0f);
            float halfh = 2.0;
            float halfw = aspect*halfh;
            float near = 6.0 - 2.4;
            float far = 8.7;
            projection = glm::ortho(-halfw, halfw, -halfh, halfh, near, far);
        }else if(view_mode == 4){ //side view
            eye = glm::vec3(-6.0, 1.22, 0);
            up = glm::vec3(0.0f,1.0f,0.0f);
            target = eye + glm::vec3(1.0f,0.0f,0.0f);
            float halfh = 2.0;
            float halfw = aspect*halfh;
            float near = 3.5;
            float far = 8.6;
            projection = glm::ortho(-halfw, halfw, -halfh, halfh, near, far);
        }
        if(object_active != -1){
            float elapsed = currentFrame - object_start_time;
            if(elapsed < 1){      
                cam_t = elapsed;
            }else if(elapsed<2){
                cam_t = 1;
                obj_t[object_active] = elapsed - 1;
            }
            else if(elapsed < 4){
                obj_t[object_active] = 1;
                cam_t = 1;
            }else if(elapsed<5){
                obj_t[object_active] = 5 - elapsed;
                cam_t = 1;
            }
            else{
                obj_t[object_active] = 0;
                cam_t = 6 - elapsed;
            }
            eye = glm::mix(eye,obj_eye[object_active],cam_t);
            target = glm::mix(target,obj_target[object_active],cam_t);
            up = glm::mix(up,glm::vec3(0,1,0),cam_t);
            projection = glm::perspective(glm::radians(camera.Zoom), aspect, 0.1f, 100.0f);

            if(elapsed > 6){
                obj_t[object_active] = 0;
                cam_t = 0;
                object_active = -1;
            }
        }
        glm::mat4 view = glm::lookAt(eye, target + shake, up);
        ourShader.setMat4("projection", projection);
        ourShader.setMat4("view", view);

        model = glm::mat4(1.0f);
        model = glm::scale(model,glm::vec3(0.0254,0.0254,0.0254));
        ourShader.setMat4("model",model);
        room2.Draw(ourShader);
        //drawing the kitchen
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(-0.6, 0, -2.18));
        ourShader.setMat4("model",model);
        electric_stove.Draw(ourShader);
        //drawing the electric stove
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(-1.6, 0, -2.2 + obj_t[4]*2));
        ourShader.setMat4("model",model);
        wooden_cabinet.Draw(ourShader);
        //drawing the wooden cabinet
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(1.5, 0.8, 0.1));
        ourShader.setMat4("model",model);
        brass_pot.Draw(ourShader);
        //drawing the brass pot
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(1.5, 0, -0.5));
        model = glm::rotate(model,glm::radians(90.0f),glm::vec3(0,1,0));
        model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1,0,0));
        ourShader.setMat4("model",model);
        dining_table.Draw(ourShader);
        //drawing the dining table
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(0.64 - 0.8 * obj_t[1], 0, -0.5));
        model = glm::rotate(model,glm::radians(90.0f),glm::vec3(0,1,0));
        model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1,0,0));
        ourShader.setMat4("model",model);
        dining_chair.Draw(ourShader);
        //drawing the dining chair
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(-0.6, 0.86, -2.1));
        model = glm::scale(model,glm::vec3(1+obj_t[2],1+obj_t[2],1+obj_t[2]));
        model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1,0,0));
        ourShader.setMat4("model",model);
        electric_kettle.Draw(ourShader);
        //drawing the electric kettle
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(-1.6, 1.18, -2.12 + obj_t[4]*2));
        model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1,0,0));
        ourShader.setMat4("model",model);
        microwave.Draw(ourShader);
        //drawing the microwave
        fan_angle += 720*deltaTime*obj_t[0];
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(1.5, 2.44, -0.5));
        model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1,0,0));
        ourShader.setMat4("model",model);
        fan.meshes[0].Draw(ourShader);
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(1.5, 2.44, -0.5));
        model = glm::rotate(model,glm::radians(fan_angle),glm::vec3(0,1,0));
        model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1,0,0));
        ourShader.setMat4("model",model);
        fan.meshes[1].Draw(ourShader);
        //drawing the fan
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(1.5, 0.8, -0.8));
        model = glm::rotate(model,glm::radians(-90.0f),glm::vec3(1,0,0));
        ourShader.setMat4("model",model);
        brass_candleholders.meshes[0].Draw(ourShader);
        glm::mat4 flam_model = glm::mat4(1.0f);
        flam_model = glm::translate(flam_model,glm::vec3(1.5, 1.52, -0.8));
        flam_model = glm::scale(flam_model,glm::vec3(1,flicker*(1+obj_t[3]),1));
        flam_model = glm::translate(flam_model,glm::vec3(-1.5, -1.52, 0.8));
        flam_model*=model;
        ourShader.setBool("glow",true);
        ourShader.setMat4("model",flam_model);
        brass_candleholders.meshes[1].Draw(ourShader);
        ourShader.setBool("glow",false);
        //drawing the brass candleholders

    }
    if(view_mode != 0 && object_active==-1){
        bool walking = camera.Position != old_pos;
        float angle = 0.0f;
        if(walking){
            walking_time+=deltaTime;
            angle = 20 * sin(8 * walking_time);
        }else{
            angle = 0;
        }
        
        model = glm::mat4(1.0f);
        model = glm::translate(model,glm::vec3(camera.Position.x,0,camera.Position.z));
        model = glm::rotate(model,glm::radians(90-camera.Yaw),glm::vec3(0.0f,1.0f,0.0f));
        ourShader.setMat4("model",model);
        detective.meshes[0].Draw(ourShader);
        glm::mat4 leg = glm::mat4(1.0f);
        leg = glm::translate(leg , glm::vec3(0, 0.9, 0.05));
        leg = glm::rotate(leg,glm::radians(angle),glm::vec3(1,0,0));
        leg = glm::translate(leg , glm::vec3(0, -0.9, -0.05));
        leg = model * leg;
        ourShader.setMat4("model",leg);
        detective.meshes[1].Draw(ourShader);
        leg = glm::mat4(1.0f);
        leg = glm::translate(leg , glm::vec3(0, 0.9, 0.05));
        leg = glm::rotate(leg,glm::radians(-angle),glm::vec3(1,0,0));
        leg = glm::translate(leg , glm::vec3(0, -0.9, -0.05));
        leg = model * leg;
        ourShader.setMat4("model",leg);
        detective.meshes[2].Draw(ourShader);
        //drawing the detective
    }
        glDisable(GL_DEPTH_TEST);
        ourShader.setBool("glow",true);
        glm::mat4 proj = glm::ortho(0.0f,800.0f,0.0f,600.0f);
        ourShader.setMat4("projection",proj);
        ourShader.setMat4("view",glm::mat4(1.0f));
        glBindVertexArray(vao_square);
        ourShader.setInt("material.texture_diffuse1",0);
        bool pressed = false;
        for(int i = 0;i<4;i++){
            glm::mat4 mod = glm::mat4(1.0f);
            mod = glm::translate(mod,glm::vec3(160 + 160*i, 560, 0));
            mod = glm::scale(mod,glm::vec3(150,50,1));
            ourShader.setMat4("model",mod);
            if((view_mode == 0 || view_mode == 1) && i == 3){
                pressed = true;
            }else if(view_mode == 2 && i==0){
                pressed = true;
            }else if(view_mode == 3 && i == 1){
                pressed = true;
            }else if(view_mode == 4 && i == 2){
                pressed = true;
            }
            glBindTexture(GL_TEXTURE_2D,pressed ? btn_on[i] : btn[i]);
            pressed = false;
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }
        ourShader.setBool("glow",false);
        glEnable(GL_DEPTH_TEST);
        glBindVertexArray(0);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    if(sound_ok){
        ma_engine_uninit(&engine);
        ma_sound_uninit(&music);
    }
    glfwTerminate();
    return 0;
}