#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "GL_Error.h"
#include "Texture.h"
#include "Camera.h"

class Shader
{
public:
	unsigned int m_shaderProgramId;

private:
	// 顶点着色器
	unsigned int m_vertexShaderId;
	unsigned int m_vertexType = GL_VERTEX_SHADER;
	std::string m_vertexShaderSource;

	// 片元着色器
	unsigned int m_fragmentShaderId;
	unsigned int m_fragmentType = GL_FRAGMENT_SHADER;
	std::string m_fragmentShaderSource;

	// 几何着色器
	unsigned int m_geometryShaderId;
	unsigned int m_geometryType = GL_GEOMETRY_SHADER;
	std::string m_geometryShaderSource;

	std::unordered_map<std::string, int> m_Cache;


public:
	// 三个路径：顶点着色器路径，片元着色器路径，几何着色器路径
	Shader(const std::string& vertexCodePath, const std::string& fragmentCodePath, const std::string& geometryCodePath="");
	~Shader();

	void setView(Camera& cam, GLFWwindow* window);

	int GetUniformLocation(const std::string& name="u_Color");
	void SetUniform(const float r, const float g, const float b, const float a);
	void SetUniform1f(const float val, const std::string& name) const;
	void SetUniform1i(const int val, const std::string& name) const;
	void SetUniformV3(const glm::vec3 val, const std::string& name) const;
	void SetUniformV4(const glm::vec4 val, const std::string& name) const;

	// 设置 shader 中的 uniform sampler2D tex;
	// 参数0：Texture 对象
	// 参数1：GL_TEXTURE0 ~ GL_TEXTURE31
	// 参数2：在 frag shader 代码中texture的字符串名字
	void SetTexture(Texture& tex, unsigned int glTexId, const std::string& name) const;

	// 设置 shader 中的 uniform sampler2D tex;
	// 参数0：Texture 的 id
	// 参数1：GL_TEXTURE0 ~ GL_TEXTURE31
	// 参数2：在 frag shader 代码中texture的字符串名字
	void SetTexture(uint32_t tex, unsigned int glTexId, const std::string& name) const;
	
	void Compile();
	void Use()const;
	void Unuse()const;

	void SetUniformMat4(const glm::mat4& trans, const std::string& uniformName)const;

private:
	std::string ParseDefaultShaderSource(const std::string& file);
	
	unsigned int CompileShader(unsigned int type, const std::string& source) const;
};

