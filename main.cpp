#include <GL/glew.h> //extension wrangler
#include <iostream>
#include <GLFW/glfw3.h> //framework
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cstdio>

//Initializing all of the stuff that we'll need

// vertex shader (in glsl)
const char*  vertexShaderSource = R"glsl(
    #version 330 core
    layout (location=0) in vec3 aPos; 
    uniform mat4 transform;
    void main(){
        gl_Position = transform * vec4(aPos,1.0);
    }
)glsl";

const char* fragmentShaderSource = R"glsl(
    #version 330 core
    out vec4 FragColor;
    uniform vec3 shapeColor;
    void main(){
        FragColor= vec4(shapeColor, 1.0);
    }
)glsl"; // here fragColor's vec4 reads as : [r,g,b,a] (here alpha is always 1.0 (full opacity))

// vertices
float vertices[] = {
    -0.5f, -0.5f,  0.5f,   //front-left
     0.5f, -0.5f,  0.5f,   //front-right
     0.5f, -0.5f, -0.5f,   //back-right
    -0.5f, -0.5f, -0.5f,   //back-left
     0.0f,  0.5f,  0.0f    //top
};

GLuint indices[] = { //indexes, for the EBO 
    0, 1, 4,   //front face
    1, 2, 4,   //right face
    2, 3, 4,   //back face
    3, 0, 4,   //left face
    3, 2, 1,   //base, first half
    3, 1, 0     
};

glm::vec3 faceColors[6] = { //different colors to differentiate the faces of the pyramid
    {1.0f, 0.2f, 0.2f},  //front
    {0.1f, 0.2f, 0.3f},  //right
    {0.2f, 0.1f, 0.7f},  //back
    {0.3f, 0.3f, 0.3f},  //left
    {0.1f, 0.4f, 0.2f},  //base 1
    {0.1f, 0.4f, 0.2f}   //base 2
};

//initializing Vertex buffer object, vertex array object and element buffer object (indices)
GLuint VBO, VAO, EBO;


//transformation variables
glm::vec3 position(0.0f);
float angle = 0.0f; //we'll be incremented/decremented on control
float zScale = 1.0f; // same behavior as angle

const float D = 0.01f; //distance
const float S = 1.1f; //scaling factor

//apply transformations function (uniform (i.e to all vertexes))


glm::mat4 transformation = glm::mat4(1.0f); //identity matrix Id pointer

void processInput(GLFWwindow* window){
    if(glfwGetKey(window, GLFW_KEY_ESCAPE)==GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if(glfwGetKey(window, GLFW_KEY_W)==GLFW_PRESS)
        position.y+=D;
    if(glfwGetKey(window, GLFW_KEY_S)==GLFW_PRESS)
        position.y-=D;
    if(glfwGetKey(window, GLFW_KEY_D)==GLFW_PRESS)
        position.x+=D;
    if(glfwGetKey(window, GLFW_KEY_A)==GLFW_PRESS)
        position.x-=D;
    static bool qWasDown; //static makes its value last between function calls (stored in static storage rather than stack)
    bool qDown = glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS;
    if(qDown && !qWasDown)
        angle+=30;
    qWasDown = qDown;

    static bool eWasDown; 
    bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
    if(eDown&&!eWasDown)
        angle-=30;
    eWasDown=eDown;
    if(glfwGetKey(window, GLFW_KEY_R)==GLFW_PRESS)
        zScale*=S; //factor scaling
    if(glfwGetKey(window, GLFW_KEY_F)==GLFW_PRESS)
        zScale/=S; 
}

int main(){
    //1) we start by setting up the window 

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);   // the macOS-mandatory one

    GLFWwindow* window = glfwCreateWindow(800, 800, "OpenGL Pyramid", NULL, NULL);

    if(window==NULL){ //in case window creation fails
        std::cerr << "window failed to create\n";
        glfwTerminate();
        return 1; 
    }

    glfwMakeContextCurrent(window);
    glewExperimental = GL_TRUE; 
    glewInit();

    glEnable(GL_DEPTH_TEST); 

    //2) loading source glsl shaders

    // creating empty program
    GLuint shaderProgram = glCreateProgram();

    //allocating shader container
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);

    //3) compiling glsl source 

    glCompileShader(vertexShader);
    glCompileShader(fragmentShader);

    int success;
    //checking compilation success : 
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);

    if(!success){ //scenario where vertex shader compilation fails
        std::cerr << "Vertex shader program compilation failed\n";
        glfwTerminate();
        return 1; 

    }
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);


    if(!success){ //scenario where fragment shader compilation fails
        std::cerr << "Fragment shader program compilation failed\n";
        glfwTerminate();
        return 1; 
    }

    //now we need to attach our compiled shader to program

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);

    //linking
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);

    if(!success){ //linking failure check
        std::cerr << "Linking of shader program failed\n";
        glfwTerminate();
        return 1; 
    }

    //freeing up the shader ressources as linking succeeeded

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    //uniform vars loc
    int transformLoc = glGetUniformLocation(shaderProgram,"transform"); //"address" of the transform variable in our glsl source
    int colorLoc = glGetUniformLocation(shaderProgram, "shapeColor"); //same process for the shadeColor var

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    //Bind the VBO/VAO/EBO for the pyramid
    
    //VAO first

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW); //moving VBO into the GPU's VRAM

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);


    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE, 3*sizeof(float), (void*)0); //socket 0 reads 3 floats per vertex, with stride of 12 bytes, starting at address 0
    glEnableVertexAttribArray(0); //switch socket 0 on

        //adding the projection and view matrices

    // 1) view matrix

    /* here we need to make sur that we are far enough on the z axis such that the pyramid is not in the camera
     and ofc pointing the camera towards the origin*/

    //view matrix
    glm::mat4 view = glm::lookAt(
        glm::vec3(0.0f,0.0f,3.0f), //position, scales when triangle grows but not shrinks
        glm::vec3(0.0f,0.0f,0.0f), //at (lookin at the origin)
        glm::vec3(0.0f,1.0f,0.0f) //up  (the y axis)
    );

    //projection matrix (perspective)

    glm::mat4 proj = glm::perspective(
        glm::radians(45.0f), //45 is a common fovy
        1.0f, //800/800 window = 1
        0.1f, //near (from camera)
        10.0f //far
    );

    //finally
    //Render loop
    while(!glfwWindowShouldClose(window)){
        processInput(window);

        //Rendering commands here
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f); //plain black
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


        glUseProgram(shaderProgram);
        //rebuilding the movement transformationtransformationf
        transformation = glm::mat4(1.0f); //reset
        transformation = glm::translate(transformation, position); //multiplying with "random transformaitons" T*Id
        transformation = glm::rotate(transformation, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f)); // the 3rd vector is the axis of rotation 
        transformation = glm::scale(transformation, glm::vec3(1.0f, 1.0f, zScale)); //scaling transformation S*T*Id

        transformation = proj*view*transformation; //combining in the right order of matrix multiplication

        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(transformation));

        glBindVertexArray(VAO);
         for (int i = 0; i < 6; i++) { // passing respective color uniforms
            glUniform3f(colorLoc, faceColors[i].r, faceColors[i].g, faceColors[i].b);
            glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_INT, (void*)(i * 3 * sizeof(GLuint)));//re-drawing
        }
        glfwSwapBuffers(window); //publishes the result frame in the frame buffer, ready to display (double buffering)
        glfwPollEvents(); //finally updates the GLFW_KEY table
    }


    //freeing up ressources
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;

}

















