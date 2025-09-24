#undef GLFW_DLL
#include <iostream>
#include <stdio.h>
#include <string>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <vector>
#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Libs/Shader.h"
#include "Libs/Window.h"
#include "Libs/Mesh.h"
#include "Libs/stb_image.h"

const GLint WIDTH = 800, HEIGHT = 600;

Window mainWindow;
std::vector<Mesh *> meshList;
std::vector<Shader *> shaderList;

// Vertex Shader & Fragment Shader paths
static const char *vShader = "Shaders/shader.vert";
static const char *fShader = "Shaders/shader.frag";

// Camera globals
glm::vec3 cameraPos(1.0f, 0.5f, 2.0f);
glm::vec3 cameraDirection(0.0f, 0.0f, -1.0f);
glm::vec3 up(0.0f, 1.0f, 0.0f);
glm::vec3 cameraRight = glm::normalize(glm::cross(cameraDirection, up));
glm::vec3 cameraUp = glm::normalize(glm::cross(cameraRight, cameraDirection));

//lightColour(1.0f, 1.0f, 0.0f) ,yellow(1.0f, 1.0f, 0.0f), cyan(0.0f, 1.0f, 1.0f)
glm::vec3 lightColour = glm::vec3(0.0f, 1.0f, 1.0f);

float yaw = -90.0f;
float pitch = -15.0f;
double lastX = WIDTH / 2.0;
double lastY = HEIGHT / 2.0;
bool firstMouse = true;

// Mouse drag globals
bool isDragging = false;
float sensitivity = 0.1f;

// Mouse button callback
void mouse_button_callback(GLFWwindow *window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT)
    {
        if (action == GLFW_PRESS)
            isDragging = true;
        else if (action == GLFW_RELEASE)
            isDragging = false;
    }
}

// Create Indexed Triangle (Pyramid-like)
void CreateTriangle()
{
    GLfloat vertices[] =
        {
            // pos                   //TexCoord
            -1.0f, -1.0f, 0.0f, 0.0f, 0.0f,
             0.0f, -1.0f, 1.0f, 0.5f, 0.0f,
             1.0f, -1.0f, 0.0f, 1.0f, 0.0f,
             0.0f,  1.0f, 0.0f, 0.5f, 1.0f};

    unsigned int indices[] =
        {
            0, 3, 1, // triangle 0
            1, 3, 2, // triangle 1
            2, 3, 0, // triangle 2
            0, 1, 2  // base
        };

    Mesh *obj1 = new Mesh();
    obj1->CreateMesh(vertices, indices, 20, 12);

    // Push the same object 10 times
    for (int i = 0; i < 10; i++)
        meshList.push_back(obj1);
}

// Create shader program
void CreateShaders()
{
    Shader *shader1 = new Shader();
    shader1->CreateFromFiles(vShader, fShader);
    shaderList.push_back(shader1);
}

// Load OBJ Model
void CreateOBJ()
{
    Mesh *obj1 = new Mesh();
    bool loaded = obj1->CreateMeshFromOBJ("Models/suzanne.obj");
    if (loaded)
    {
        for (int i = 0; i < 10; i++)
        {
            meshList.push_back(obj1);
        }
    }
    else
    {
        std::cout << "Failed to load model" << std::endl;
    }
}

int main()
{
    // === Initialize window and OpenGL context first ===
    mainWindow = Window(WIDTH, HEIGHT, 3, 3);
    mainWindow.initialise();

    // Enable depth testing
    glEnable(GL_DEPTH_TEST);

    // === Load texture AFTER OpenGL context exists ===
    unsigned int texture1;
    glGenTextures(1, &texture1);
    glBindTexture(GL_TEXTURE_2D, texture1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width1, height1, nrChannels1;
    unsigned char *data1 = stbi_load("Textures/uvmap.png", &width1, &height1, &nrChannels1, 0);
    if (!data1)
    {
        std::cerr << "Failed to load texture: " << stbi_failure_reason() << "\n";
        return -1;
    }
    else
    {
        GLenum format = GL_RGB;
        if (nrChannels1 == 1)
            format = GL_RED;
        else if (nrChannels1 == 3)
            format = GL_RGB;
        else if (nrChannels1 == 4)
            format = GL_RGBA;

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width1, height1, 0, format, GL_UNSIGNED_BYTE, data1);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data1);
    }

    // === Create geometry and shaders ===
    //CreateTriangle();
    CreateShaders();
    CreateOBJ();

    // Shader uniform locations
    shaderList[0]->UseShader();
    GLuint uniformModel = shaderList[0]->GetUniformLocation("model");
    GLuint uniformProjection = shaderList[0]->GetUniformLocation("projection");
    GLuint uniformView = shaderList[0]->GetUniformLocation("view");
    GLint uniformTexture1 = shaderList[0]->GetUniformLocation("texture1");

    // Projection matrix (perspective)
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        (GLfloat)mainWindow.getBufferWidth() / (GLfloat)mainWindow.getBufferHeight(),
        0.1f, 100.0f);

    // Pyramid positions
    glm::vec3 pyramidPositions[] =
        {
            glm::vec3(0.0f, 0.0f, -2.5f),
            glm::vec3(2.0f, 5.0f, -15.0f),
            glm::vec3(-1.5f, -2.2f, -2.5f),
            glm::vec3(-3.8f, -2.0f, -12.3f),
            glm::vec3(2.4f, -0.4f, -3.5f),
            glm::vec3(-1.7f, 3.0f, -7.5f),
            glm::vec3(1.3f, -2.0f, -2.5f),
            glm::vec3(1.5f, 2.0f, -2.5f),
            glm::vec3(1.5f, 0.2f, -1.5f),
            glm::vec3(-1.3f, 1.0f, -1.5f)};

    // Set mouse button callback
    glfwSetMouseButtonCallback(mainWindow.getWindow(), mouse_button_callback);

    // Main render loop
    while (!mainWindow.getShouldClose())
    {
        glfwPollEvents();

        // Keyboard movement
        float cameraSpeed = 0.05f;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_W) == GLFW_PRESS)
            cameraPos += cameraSpeed * cameraDirection;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_S) == GLFW_PRESS)
            cameraPos -= cameraSpeed * cameraDirection;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_A) == GLFW_PRESS)
            cameraPos -= glm::normalize(glm::cross(cameraDirection, cameraUp)) * cameraSpeed;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_D) == GLFW_PRESS)
            cameraPos += glm::normalize(glm::cross(cameraDirection, cameraUp)) * cameraSpeed;

        // Clear screen
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Mouse drag update
        double mouseX, mouseY;
        glfwGetCursorPos(mainWindow.getWindow(), &mouseX, &mouseY);
        if (isDragging)
        {
            if (firstMouse)
            {
                lastX = mouseX;
                lastY = mouseY;
                firstMouse = false;
            }

            float xoffset = mouseX - lastX;
            float yoffset = lastY - mouseY; // Y reversed
            lastX = mouseX;
            lastY = mouseY;

            xoffset *= sensitivity;
            yoffset *= sensitivity;

            yaw += xoffset;
            pitch += yoffset;

            if (pitch > 89.0f)
                pitch = 89.0f;
            if (pitch < -89.0f)
                pitch = -89.0f;

            cameraDirection.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
            cameraDirection.y = sin(glm::radians(pitch));
            cameraDirection.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
            cameraDirection = glm::normalize(cameraDirection);

            cameraRight = glm::normalize(glm::cross(cameraDirection, up));
            cameraUp = glm::normalize(glm::cross(cameraRight, cameraDirection));
        }
        else
        {
            firstMouse = true;
        }

        // View matrix
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraDirection, cameraUp);

        // Use shader
        shaderList[0]->UseShader();
        glUniformMatrix4fv(uniformProjection, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(uniformView, 1, GL_FALSE, glm::value_ptr(view));
        glUniform1i(uniformTexture1, 0);

        // Bind texture
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture1);

        // Draw pyramids
        for (int i = 0; i < 10; i++)
        {
            glm::mat4 model(1.0f);
            model = glm::translate(model, pyramidPositions[i]);
            model = glm::rotate(model, glm::radians(2.0f * i), glm::vec3(1.0f, 0.3f, 0.5f));
            model = glm::scale(model, glm::vec3(0.8f, 0.8f, 1.0f));

            glUniformMatrix4fv(uniformModel, 1, GL_FALSE, glm::value_ptr(model));
            glUniform3fv(shaderList[0]->GetUniformLocation("lightColour"), 1, (GLfloat *)&lightColour);

            meshList[i]->RenderMesh();
        }

        glUseProgram(0);
        mainWindow.swapBuffers();
    }

    // Cleanup
    for (auto mesh : meshList)
        delete mesh;
    for (auto shader : shaderList)
        delete shader;

    return 0;
}
