#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <random>
#include <memory>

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
	glm::vec3 TanDir;							//	横向切线方向
	std::shared_ptr<Node> NextNode=nullptr;

	float Size=0;
	bool IsLeaf;
	Node() :Id(0), Position(0), IsLeaf(false),TanDir(1.0,0.0,0.0) {}
	Node(float v) :Id(0), Position(v),IsLeaf(false), TanDir(1.0, 0.0, 0.0) {}
};

float GenRandom(float minVal, float maxVal)
{
	std::random_device rd;

	// 用 Mersenne Twister 算法作为生成器
	std::mt19937 gen(rd());
	std::uniform_real_distribution<> distReal(minVal, maxVal);
	//return minVal + ((float)rand()) / RAND_MAX * (maxVal - minVal);
	return distReal(gen);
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
	float theta = GenRandom(minAngleRadian, maxAngleRadian); // 偏移角，弧度
	float phi = GenRandom(0.0f,2.0f * PI); // 绕v旋转

	// 在局部坐标系下：v朝z轴，u和w是正交基
	glm::vec3 newDir =
		v * cos(theta) +
		(u * cos(phi) + w * sin(phi)) * sin(theta);

	return glm::normalize(newDir);
}

// 生成一个绕某根轴旋转的矩阵
glm::mat4 RotateMatrixAlongAxis(const glm::vec3& axis, float angleRadian)
{
	return glm::rotate(glm::mat4(1.0f), angleRadian, axis);
}

class LSystemTree
{
public:
	LSystemTree():OriginPoint(0.0f)
	{
	}

public:

	struct	NodeState
	{
		float Width = 1.0f;
		float SegmentLength = 10.0f;
		float DivergenceAngle1 = 94.74;
		float DivergenceAngle2 = 132.63;
		float BranchingAngle = 18.95;
		float Lr = 1.0 / 1.109;
		float Wr = 1.0 / 1.732;
		float E = 0.27;
		glm::vec3 TropismVector = glm::vec3(0.0f, 1.0f, 0.0f);
		glm::vec3 HeadDirection = glm::vec3(0.0f, 1.0f, 0.0f);
		glm::vec3 LeftDirection = glm::vec3(-1.0f, 0.0f, 0.0f);
		glm::vec3 UpDirection = glm::vec3(0.0f, 0.0f, 1.0f);

	};

	glm::vec3 OriginPoint = glm::vec3(0.0f);
	glm::vec3 CurrentPoint = glm::vec3(0.0f);
	std::vector<std::shared_ptr<Node>> Points;
	std::shared_ptr<Node> CurrentNodePtr = nullptr;
	std::vector<unsigned int> NodeIndices;

	void AFunction(int CurIteration, int MaxIteration, NodeState nodeState);
	void FFunction(NodeState nodeState);
	// 更新旋转后的信息
	void UpdateRotateState(const glm::vec3 axis, float AngleDegree, NodeState& nodeState);

	void Generate(int Iteration, float W = .15f, float L = .5f);
	
	std::string Axiom = "!FFFFlA";
	std::unordered_map<char, std::string> Rule = {
		{'A', "!F[&FA]l[&FA]L[&FA]"},
	};
	std::string GenString = "";
};


void LSystemTree::Generate(int Iteration, float W, float L)
{
	GenString = Axiom;
	for (int i = 0; i < Iteration; ++i)
	{
		std::string buf="";
		for (auto ch : GenString)
		{
			if (Rule.count(ch))
			{
				buf += Rule[ch];
			}
			else
			{
				buf += ch;
			}
		}
		GenString = buf;
	}
	std::cout << "Lsystem gen string: " << GenString << std::endl;
	std::vector<NodeState> nodeStateStack;
	NodeState nodeState;
	nodeState.Width = W; // 初始化宽度
	nodeState.SegmentLength = L;

	//for (auto ch : GenString)
	//{
	//	if ('!' == ch)
	//	{
	//		nodeState.Width *= nodeState.Wr;
	//	}
	//	else if ('F' == ch)
	//	{

	//	}
	//}

	// 起点
	auto originNode = std::make_shared<Node>();
	originNode->Id = 0;
	originNode->Position = OriginPoint;
	originNode->TanDir = glm::vec3(-1.0f, 0.0f, 0.0f);
	originNode->IsLeaf = false;
	originNode->Size = nodeState.Width;

	CurrentPoint = OriginPoint;
	CurrentNodePtr = originNode;
	Points.push_back(originNode);

	FFunction(nodeState);
	UpdateRotateState(nodeState.HeadDirection, 40, nodeState);
	AFunction(0, Iteration, nodeState);
}

void LSystemTree::AFunction(int CurIteration, int MaxIteration, NodeState nodeState)
{
	if (CurIteration > MaxIteration)
	{
		return;
	}
	nodeState.Width *= nodeState.Wr;
	FFunction(nodeState);


	for (int i = 0; i < 2; ++i)
	{
		// 模拟分支入栈，记录节点
		std::shared_ptr<Node> CurrentNodePtrBackup = CurrentNodePtr;
		NodeState nodeStateBackup = nodeState;
		glm::vec3 CurrentPointBackup = CurrentPoint;
		if (1 == i)
		{
			UpdateRotateState(nodeState.HeadDirection, nodeState.DivergenceAngle1, nodeState);
		}
		else if (2 == i)
		{
			UpdateRotateState(nodeState.HeadDirection, nodeState.DivergenceAngle2, nodeState);
		}

		UpdateRotateState(nodeState.LeftDirection, nodeState.BranchingAngle, nodeState);
		FFunction(nodeState);
		AFunction(CurIteration + 1, MaxIteration, nodeState);
		// 出栈恢复
		CurrentNodePtr = CurrentNodePtrBackup;
		nodeState = nodeStateBackup;
		CurrentPoint = CurrentPointBackup;
	}

}
void LSystemTree::FFunction(NodeState nodeState)
{
	glm::vec3 HT_Perpencular = glm::cross(nodeState.HeadDirection, nodeState.TropismVector);
	float alpha = nodeState.E * glm::length(HT_Perpencular);

	if (alpha > 0.0001)
	{
		UpdateRotateState(HT_Perpencular, alpha, nodeState);
	}

	CurrentPoint += nodeState.SegmentLength * nodeState.HeadDirection;

	auto newNode = std::make_shared<Node>();
	newNode->Id = Points.size();
	newNode->Position = CurrentPoint;
	newNode->TanDir = nodeState.LeftDirection;
	newNode->Size = nodeState.Width;
	newNode->IsLeaf = false;


	NodeIndices.push_back(CurrentNodePtr->Id);
	NodeIndices.push_back(newNode->Id);
	CurrentNodePtr->NextNode = newNode;
	CurrentNodePtr = newNode;
	Points.push_back(newNode);
}

void LSystemTree::UpdateRotateState(const glm::vec3 axis, float AngleDegree, NodeState& nodeState)
{
	glm::mat4 RM = RotateMatrixAlongAxis(axis, glm::radians(AngleDegree));
	nodeState.HeadDirection = glm::normalize(RM * glm::vec4(nodeState.HeadDirection, 1.0));
	nodeState.LeftDirection = glm::normalize(RM * glm::vec4(nodeState.LeftDirection, 1.0));
	nodeState.UpDirection = glm::normalize(RM * glm::vec4(nodeState.UpDirection, 1.0));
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

	// 测试
	axiom = "X";
	rules = {
		{'X', "F[+X][-X][+F][-X]FX"},
		{'F', "FF"},
	};

	// 测试
	axiom = "X";
	rules = {
		{'X', "F[+X]F[-X]+X"},
		{'F', "FF"},
	};

	axiom = "F";
	rules = {
		{'X', "F[+X]F[-X]+X"},
		{'F', "F[+F]F[-F][F]"},
	};
	axiom = "X";
	rules = {
		{'X', "F[+X]F[-X]+X"},
		{'F', "FF"},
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



		int iteration = 5;
		std::string Rule = GenAxiomRule(iteration);
		std::cout << "aximos: " << Rule << std::endl;


		std::vector<std::shared_ptr<Node>> Points;		 // 各个节点
		float BaseRadias = 0.25f;			// 树越往上长，半径越小
		int LevelUp = 0;					// 往上长的阶数
		int BranchLevel = 0;				// 第几个分支
		int ForwardLevel = 0;         // 当前分支是生长程度
		std::shared_ptr<Node> Origin=std::make_shared<Node>(0.0f);						// 起点
		Origin->Size = BaseRadias;
		glm::vec3 Forward(0.0f, 1.0f, 0.0f); // 前进方向
		std::shared_ptr<Node>CurrentPoint = Origin;			// 当前点位置
		
		std::vector<std::shared_ptr<Node>> PositionStack;	// 节点堆栈
		std::vector<glm::vec3>	DirStack;			// 堆栈
		std::vector<unsigned int> PointPositionsIndices;  // 每两个下标构成一个直线

		std::vector<int> ForwardLevelStack;	// forward 次数的堆栈
		glm::vec3 UpDir(0.0f, 1.0f, 0.0);	// 上向量

		float angleDegreeZ = 0.0f;			// 绕 Z 轴旋转的角度
		glm::mat4 RotateMatZP = RotateMatrixAlongAxis(glm::vec3(0.0f, 0.0f, 1.0f), glm::radians(20.0f));
		glm::mat4 RotateMatZN = RotateMatrixAlongAxis(glm::vec3(0.0f, 0.0f, 1.0f), glm::radians(-20.0f));
		Points.emplace_back(Origin); 


		PositionStack.push_back(Origin);
		DirStack.push_back(Forward);

		for (int i=0; i < Rule.size(); ++i)
		{
			char c = Rule[i];
			if ('F' == c)
			{
				ForwardLevel++;
				PointPositionsIndices.push_back(CurrentPoint->Id); // 记录起点的 index
				auto newNode = std::make_shared<Node>(0.0f);
				newNode->Id = Points.size();
				glm::vec3 Dir = (BranchLevel) ? ForwardDeviate(Forward, PI / 24, PI / 16) : Forward;
				float Scale = (i == 0) ? 0.1f : GenRandom(0.1, 0.2);
				newNode->Position = CurrentPoint->Position + Dir * Scale;

		
				float radiasScale = std::exp(-(0.05 + 0.05 * (1 - std::exp(-(float)BranchLevel / iteration))) * ForwardLevel); //1 /(1 + 0.5 * ForwardLevel)
				newNode->Size = radiasScale * BaseRadias;


				PointPositionsIndices.push_back(newNode->Id); // 记录终点的 index
				CurrentPoint->NextNode = newNode;

				// 更新新节点的切线
				glm::vec3 tanDir = glm::normalize(glm::cross(UpDir, Forward));
				newNode->TanDir = tanDir;
				CurrentPoint = newNode;
				// 生成叶片
				if (BranchLevel >= 2 && (rand() % 100) < 180)
				{
					newNode->IsLeaf = true;
				}

				// 更新全部顶点
				Points.push_back(newNode);


			}
			else if ('[' == c)
			{
				BranchLevel++;
				PositionStack.push_back(CurrentPoint);
				DirStack.push_back(Forward);
				ForwardLevelStack.push_back(ForwardLevel);
			}
			else if ('+' == c)
			{
				angleDegreeZ += 20.0f;
				//Forward = ForwardDeviate(Forward, PI/6, PI/5.0f);
				Forward = RotateMatZP * glm::vec4(Forward, 1.0f);
			}
			else if ('-' == c)
			{
				angleDegreeZ -= 20.0f;
				Forward = RotateMatZN * glm::vec4(Forward, 1.0f);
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
		LSystemTree Lst;
		Lst.Generate(5);
		std::cout << "lsystem tree: points num: " << Lst.Points.size() << std::endl;
		// 提取顶点数据信息
		std::vector<float> PositionsBuffer;
		for (auto& node : Lst.Points)
		{
			PositionsBuffer.push_back(node->Position.x);
			PositionsBuffer.push_back(node->Position.y);
			PositionsBuffer.push_back(node->Position.z);
			PositionsBuffer.push_back(node->TanDir.x);
			PositionsBuffer.push_back(node->TanDir.y);
			PositionsBuffer.push_back(node->TanDir.z);
			PositionsBuffer.push_back(node->Size);
			if (node->NextNode == nullptr || node->IsLeaf) { // 根据是不是有下一个节点，来判断当前是不是叶节点
				PositionsBuffer.push_back(1);
				//std::cout << "leaf" << std::endl;
			}
			else {
				PositionsBuffer.push_back(0);
			}
			
		}
		std::cout << "total num of points: " << Points.size() << std::endl;
		// 构建顶点几何
		Shader* LsysShaderPtr = new Shader("shader/LsystemPlant/Lsys.vert", "shader/LsystemPlant/Lsys.frag", "shader/LsystemPlant/Lsys.geom");
		VertexBuffer* LsysVbPtr = new VertexBuffer(PositionsBuffer.data(), PositionsBuffer.size() * sizeof(PositionsBuffer[0]));
		LsysVbPtr->Push<float>(3, false);
		LsysVbPtr->Push<float>(3, false);
		LsysVbPtr->Push<float>(1, false);
		LsysVbPtr->Push<float>(1, false);
		//IndexBuffer* LsysIbPtr = new IndexBuffer(PointPositionsIndices.data(), PointPositionsIndices.size());;
		IndexBuffer* LsysIbPtr = new IndexBuffer(Lst.NodeIndices.data(), Lst.NodeIndices.size());;
		LsysIbPtr->Bind();
		VertexArray* LsysVaPtr = new VertexArray(LsysVbPtr, LsysIbPtr);
		//std::cout << sizeof(glm::vec3) << std::endl;
		//std::cout << "line indices: \n";
		//for (int i = 0; i < PointPositionsIndices.size() /2; ++i) {
		//	std::cout << "line: " << PointPositionsIndices[i * 2] << " " << PointPositionsIndices[i * 2 + 1] << std::endl;
		//}
		std::cout << "line index size: " << LsysIbPtr->GetCount() << std::endl;
		

		glEnable(GL_DEPTH_TEST);   // 开启深度测试
		glDepthFunc(GL_LESS);      // 指定深度比较方式（默认是 GL_LESS）
		glfwWindowHint(GLFW_SAMPLES, 4);
		while (!glfwWindowShouldClose(window)) {

			float currentTime = glfwGetTime();

			glfwGetFramebufferSize(window, &screenWidth, &screenHeight);
			glViewport(0, 0, screenWidth, screenHeight);
			// render here
			GLCall(glClearColor(0.9f, 0.9f, 0.9f, 1.0f));
			GLCall(glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT));

			camera.updateCamera(window);

			//glm::mat4 model(1.0f);
			//model = glm::rotate(model, 0.1f * currentTime, glm::vec3(0.0f, 1.0f, 0.0f));


			LsysShaderPtr->Use();
			LsysShaderPtr->setView(camera, window);
			//LsysShaderPtr->SetUniformMat4(model, "model");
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