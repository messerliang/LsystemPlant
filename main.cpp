#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <string>
#include <unordered_map>


#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Camera.h"
#include "constants.h"


int main() {
		std::cout << "hello world\n";

		if (!glfwInit()) {
			std::cout << "glfwInit failed\n";
			return -1;
		}

		// 读取当前显示器的信息
		GLFWmonitor* monitor = glfwGetPrimaryMonitor();
		const GLFWvidmode* mode = glfwGetVideoMode(monitor);
		std::cout << "screen info:\n";
		std::cout << "width: " << mode->width << ", height: " << mode->height << std::endl;
		std::cout << "refresh rate: " << mode->refreshRate << std::endl;
		std::cout << "RGB bits: " << mode->redBits << ", " << mode->greenBits << ", " << mode->blueBits << std::endl;

		// 配置上下文
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

		// 创建窗口
		int screenWidth = 800, screenHeight = 800;
		GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "depth test", nullptr, nullptr);
		if (!window) {
			std::cerr << "window create failed\n";
			glfwTerminate();
			return -1;
		}

		glfwMakeContextCurrent(window);
		glewExperimental = GL_TRUE;

		// 初始化 GLEW（必须在上下文创建后）
		if (glewInit() != GLEW_OK) {
			std::cerr << "Failed to initialize GLEW\n";
			return -1;
		}

		camera.bindCallbackToWindow(window);

		float positions[] = {
			// Positions        
			// 后部
			-1.0f, -1.0f, -1.0f,
			 1.0f, -1.0f, -1.0f,
			 1.0f,  1.0f, -1.0f,
			-1.0f,  1.0f, -1.0f,

			// 前面4个点
			-1.0f, -1.0f,  1.0f,
			 1.0f, -1.0f,  1.0f,
			 1.0f,  1.0f,  1.0f,
			-1.0f,  1.0f,  1.0f,
		};
		uint32_t indices[] = {
				3,0,1,
				3,1,2,

				7,4,0,
				7,0,3,

				6,5,1,
				6,1,2,

				7,4,5,
				7,5,6,

				6,2,3,
				6,3,7,

				5,1,0,
				5,0,4,

		};
		
		VertexBuffer* vbPtr = new VertexBuffer(positions, sizeof(positions));
		vbPtr->Push<float>(3, false);
		IndexBuffer* ibPtr = new IndexBuffer(indices, sizeof(indices) / sizeof(indices[0]));
		VertexArray* vaPtr = new VertexArray(vbPtr, ibPtr);

		//Shader* shaderPtr = new Shader("shader/basic/basic.vert", "shader/basic/basic.frag", "shader/basic/basic.geom");
		Shader* shaderPtr = new Shader("shader/LineGeomShader/lineGeom.vert", "shader/LineGeomShader/lineGeom.frag", "shader/LineGeomShader/lineGeom.geom");


		float vertices[] = {
			-0.5f,  0.5f, 0.0f,
			 0.5f,  0.5f, 0.0f,
			 0.5f, -0.5f, 0.0f,
			-0.5f, -0.5f, 0.0f,
		};
		unsigned int lineIndices[] = {
			3, 0, 1, 2,
			0, 1, 2, 3,
			1, 2, 3, 0,
			2, 3, 0, 1,
		};
		VertexBuffer* lineVbPtr = new VertexBuffer(vertices, sizeof(vertices));
		lineVbPtr->Push<float>(3, false);
		IndexBuffer* lineIbPtr = new IndexBuffer(lineIndices, sizeof(lineIndices) / sizeof(lineIndices[0]));
		VertexArray* lineVaPtr = new VertexArray(lineVbPtr, lineIbPtr);
		// 生成 LSystem Plant



		while (!glfwWindowShouldClose(window)) {
			glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
			glViewport(0, 0, screenWidth, screenHeight);
			// render here
			GLCall(glClearColor(0.9f, 0.9f, 0.9f, 1.0f));
			GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

			camera.updateCamera(window);

			shaderPtr->Use();
			shaderPtr->setView(camera, window);
			shaderPtr->SetUniform1f(0.25f, "lineWidth");
			shaderPtr->SetUniform1i(8, "segmentsNumber");

			lineVaPtr->Bind();
			lineIbPtr->Bind();
			//GLCall(glDrawArrays(GL_LINE_STRIP, 0, 4));
			GLCall(glDrawElements(GL_LINES_ADJACENCY, lineIbPtr->GetCount(), GL_UNSIGNED_INT, 0));

			glfwSwapBuffers(window);
			glfwPollEvents();
		}

		glfwTerminate();
}