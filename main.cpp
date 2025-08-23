#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <random>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cstdlib>
#include <ctime>

#include "VertexArray.h"
#include "VertexBuffer.h"
#include "IndexBuffer.h"
#include "Camera.h"
#include "constants.h"

constexpr double PI = 3.14159265358979323846;

struct Node
{
	int Id;
	glm::vec3 Position;
	int NextId = -1;

	float Size=0;
	bool IsLeaf;
	Node() :Id(0), Position(0), IsLeaf(false) {}
	Node(float v) :Id(0), Position(v),IsLeaf(false) {}
};

float GenRandom(float minVal, float maxVal)
{
	return minVal + ((float)rand()) / RAND_MAX * (maxVal - minVal);
}

// 将轴在给定的一个圆锥面上进行偏移
glm::vec3 ForwardDeviate(glm::vec3 v,float minAngleRadian, float maxAngleRadian = PI / 2) {
	v = glm::normalize(v);

	// 找一个和 v 不平行的向量
	glm::vec3 helper = (fabs(v.x) < 0.9f) ? glm::vec3(1, 0, 0) : glm::vec3(0, 1, 0);

	// 构造一个正交基 (u, w, v)
	glm::vec3 u = glm::normalize(glm::cross(helper, v));
	glm::vec3 w = glm::normalize(glm::cross(v, u));

	// 随机角度
	float theta = minAngleRadian + ((float)rand() / RAND_MAX) * (maxAngleRadian - minAngleRadian); // 偏移角，弧度
	float phi = ((float)rand() / RAND_MAX) * 2.0f * PI; // 绕v旋转

	// 在局部坐标系下：v朝z轴，u和w是正交基
	glm::vec3 newDir =
		v * cos(theta) +
		(u * cos(phi) + w * sin(phi)) * sin(theta);

	return glm::normalize(newDir);
}

std::string GenAxiomRule(int iteration)
{
	// 生成 LSystem Plant：树枝分叉
	//std::string axiom = "X";
	//std::unordered_map<char, std::string> rules = {
	//	{'X', "F[+X]F[-X]+F"},
	//	{'F', "FF"},
	//};
	
	//std::string axiom = "X";
	//std::unordered_map<char, std::string> rules = {
	//	{'F', "FF"},
	//	{'X', "F[+X]F[-X]FX"},
	//};
	//

	// 花朵
	
	std::string axiom = "X";
	std::unordered_map<char, std::string> rules = {
		{'F', "FF"},
		{'X', "F+[[X]-X]-F[-FX]+X"},
	};

	std::string s = axiom;
	std::string sBuf = "";
	for (int i = 0; i < iteration; ++i)
	{
		sBuf = "";
		for (auto c : s)
		{
			if (rules.count(c))
			{
				sBuf += rules[c];
			}
			else
			{
				sBuf += c;
			}
		}
		s = sBuf;
	}
	return s;
}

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
		vbPtr->Push<float>(4, false);
		IndexBuffer* ibPtr = new IndexBuffer(indices, sizeof(indices) / sizeof(indices[0]));
		VertexArray* vaPtr = new VertexArray(vbPtr, ibPtr);

		//Shader* shaderPtr = new Shader("shader/basic/basic.vert", "shader/basic/basic.frag", "shader/basic/basic.geom");
		Shader* shaderPtr = new Shader("shader/LineAdjGeomShader/lineGeom.vert", "shader/LineAdjGeomShader/lineGeom.frag", "shader/LineAdjGeomShader/lineGeom.geom");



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



		int iteration = 4;
		std::string Rule = GenAxiomRule(iteration);
		std::cout << "aximos: " << Rule << std::endl;


		std::vector<Node> Points;		 // 各个节点
		float BaseRadias = 0.25f;			// 树越往上长，半径越小
		int LevelUp = 0;					// 往上长的阶数
		int BranchLevel = 0;				// 第几个分支
		int ForwardLevel = 0;         // 当前分支是生长程度
		Node Origin(0.0f);						// 起点
		Origin.Size = BaseRadias;
		glm::vec3 Forward(0.0f, 1.0f, 0.0f); // 前进方向
		Node CurrentPoint = Origin;			// 当前点位置
		std::vector<Node> PositionStack;	// 节点堆栈
		std::vector<glm::vec3>	DirStack;			// 堆栈
		std::vector<unsigned int> PointPositionsIndices;  // 每两个下标构成一个直线

		std::vector<int> ForwardLevelStack;	// forward 次数的堆栈

		Points.emplace_back(Origin); 


		PositionStack.push_back(Origin);
		DirStack.push_back(Forward);

		for (int i=0; i < Rule.size(); ++i)
		{
			char c = Rule[i];
			if ('F' == c)
			{
				ForwardLevel++;

				PointPositionsIndices.push_back(CurrentPoint.Id); // 记录起点的 index
				glm::vec3 Dir = (BranchLevel) ? ForwardDeviate(Forward, PI / 24, PI / 16) : Forward;
				float Scale = (i == 0) ? 0.1f : GenRandom(0.1, 0.2);
				CurrentPoint.Position = CurrentPoint.Position + Dir * Scale; // 更新位置
				CurrentPoint.Id = Points.size();						 // 更新下标索引
				float radiasScale = std::exp(-(0.05 + 0.05 * (1 - std::exp(-(float)BranchLevel / iteration))) * ForwardLevel); //1 /(1 + 0.5 * ForwardLevel)
				CurrentPoint.Size = radiasScale * BaseRadias;


				PointPositionsIndices.push_back(CurrentPoint.Id); // 记录终点的 index


				

				// 更新全部顶点
				Points.push_back(CurrentPoint);


			}
			else if ('[' == c)
			{
				BranchLevel++;
				PositionStack.push_back(CurrentPoint);
				DirStack.push_back(Forward);
				ForwardLevelStack.push_back(ForwardLevel);
			}
			else if ('+' == c || '-' == c)
			{
				Forward = ForwardDeviate(Forward, PI/6, PI/4.0f);
			}
			else if (']' == c)
			{
				//Node& last = Points[Points.size() - 1];
				//last.IsLeaf = true;
				BranchLevel--;
				CurrentPoint = PositionStack.back();
				PositionStack.pop_back();
				Forward = DirStack.back();
				DirStack.pop_back();
				ForwardLevel = ForwardLevelStack.back();
				ForwardLevelStack.pop_back();
			}
		}

		// 提取顶点数据信息
		std::vector<float> PositionsBuffer;
		for (auto& node : Points)
		{
			PositionsBuffer.push_back(node.Position.x);
			PositionsBuffer.push_back(node.Position.y);
			PositionsBuffer.push_back(node.Position.z);
			PositionsBuffer.push_back(node.Size);
			PositionsBuffer.push_back(node.IsLeaf);
		}
		std::cout << "total num of points: " << Points.size() << std::endl;
		// 构建顶点几何
		Shader* LsysShaderPtr = new Shader("shader/LsystemPlant/Lsys.vert", "shader/LsystemPlant/Lsys.frag", "shader/LsystemPlant/Lsys.geom");
		VertexBuffer* LsysVbPtr = new VertexBuffer(PositionsBuffer.data(), PositionsBuffer.size() * sizeof(PositionsBuffer[0]));
		LsysVbPtr->Push<float>(3, false);
		LsysVbPtr->Push<float>(1, false);
		LsysVbPtr->Push<float>(1, false);
		IndexBuffer* LsysIbPtr = new IndexBuffer(PointPositionsIndices.data(), PointPositionsIndices.size());;
		LsysIbPtr->Bind();
		VertexArray* LsysVaPtr = new VertexArray(LsysVbPtr, LsysIbPtr);
		//std::cout << sizeof(glm::vec3) << std::endl;
		std::cout << "line indices: \n";
		for (int i = 0; i < PointPositionsIndices.size() /2; ++i) {
			std::cout << "line: " << PointPositionsIndices[i * 2] << " " << PointPositionsIndices[i * 2 + 1] << std::endl;
		}
		std::cout << "line index size: " << LsysIbPtr->GetCount() << std::endl;


		while (!glfwWindowShouldClose(window)) {
			glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
			glViewport(0, 0, screenWidth, screenHeight);
			// render here
			GLCall(glClearColor(0.9f, 0.9f, 0.9f, 1.0f));
			GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

			camera.updateCamera(window);



			LsysShaderPtr->Use();
			LsysShaderPtr->setView(camera, window);
			LsysShaderPtr->SetUniform1f(0.02f, "lineWidth");
			LsysShaderPtr->SetUniform1i(8, "segmentsNumber");
			LsysVaPtr->Bind();
			LsysIbPtr->Bind();
			//GLCall(glDrawArrays(GL_POINTS, 0, Points.size()));
			GLCall(glDrawElements(GL_LINES, LsysIbPtr->GetCount(), GL_UNSIGNED_INT, 0));

			glfwSwapBuffers(window);
			glfwPollEvents();
		}

		glfwTerminate();
}