///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
// 
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"
#include "ViewManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

/**************************************************************
* LoadSceneTextures()
* 
* This function loads the textures for our reflecting pool
* and binds them to the available OpenGL texture slots.
**************************************************************/
void SceneManager::LoadSceneTextures()
{
	// Here we load the individual textures that will be
	// applied to the ground, stone border, and water
	CreateGLTexture("textures/Ground.jpg", "ground");
	CreateGLTexture("textures/Stone.jpg", "stone");
	CreateGLTexture("textures/Water.jpg", "water");
	CreateGLTexture("textures/Bushes.jpg", "bushes");
	CreateGLTexture("textures/Hedge.jpg", "hedge");
	CreateGLTexture("textures/Trunk.jpg", "trunk");
	CreateGLTexture("textures/Crown.jpg", "crown");

	// We bind our textures to their designated memory slots.
	BindGLTextures();
}
/*******************************************************
* DefineObjectMaterials()
*
* Here we define the individual material properties for
* the water , stone borders, and surrounding ground.
********************************************************/
void SceneManager::DefineObjectMaterials()
{
	OBJECT_MATERIAL material;

	// We want the water to have a strong reflective
	// appearance while maintaing its natural blue texture.
	material.diffuseColor = glm::vec3(1.50f, 1.50f, 1.50f);
	material.specularColor = glm::vec3(1.20f, 1.20f, 1.20f);
	material.shininess = 96.0f;
	material.tag = "water";
	m_objectMaterials.push_back(material);

	// Here we give the stone borders a lower reflective
	// value to maintain their natural surface appearance.
	material.diffuseColor = glm::vec3(1.50f, 1.50f, 1.50f);
	material.specularColor = glm::vec3(0.35f, 0.35f, 0.35f);
	material.shininess = 24.0f;
	material.tag = "stone";
	m_objectMaterials.push_back(material);

	// We keep the surrounding ground relatively matte
	// since gravel does reflect light like water
	material.diffuseColor = glm::vec3(3.0f, 3.0f, 3.0f);
	material.specularColor = glm::vec3(0.05f, 0.05f, 0.05f);
	material.shininess = 4.0f;
	material.tag = "ground";
	m_objectMaterials.push_back(material);

	// Increase the diffuse lightng of the bushes while maintaing 
	// a natural matte appearance with minimal surface reflection.
	material.diffuseColor = glm::vec3(1.5f, 1.5f, 1.5f);
	material.specularColor = glm::vec3(0.05f, 0.05f, 0.05f);
	material.shininess = 8.0f;
	material.tag = "bushes";
	m_objectMaterials.push_back(material);

	// Define the material for the large rectangular hedges 
	// Maintain a natural green appearance with minimal reflection.
	material.diffuseColor = glm::vec3(2.0f, 2.2f, 2.0f);
	material.specularColor = glm::vec3(0.05f, 0.05f, 0.05f);
	material.shininess = 6.0f;
	material.tag = "hedge";
	m_objectMaterials.push_back(material);

	// Establish the rough wooden surface of the tree trunks
	material.diffuseColor = glm::vec3(1.50f, 1.50f, 1.50f);
	material.specularColor = glm::vec3(0.03f, 0.03f, 0.03f);
	material.shininess = 4.0f;
	material.tag = "trunk";
	m_objectMaterials.push_back(material);

	// Establish the foliage material for the tree crowns
	material.diffuseColor = glm::vec3(2.0f, 2.2f, 2.0f);
	material.specularColor = glm::vec3(0.05f, 0.05f, 0.05f);
	material.shininess = 8.0f;
	material.tag = "crown";
	m_objectMaterials.push_back(material);
}
/***********************************************************
* SetupSceneLight()
* 
* Here we establish the primary and secondary light
* source for reflecting pool.
***********************************************************/
void SceneManager::SetupSceneLights()
{
	// We enable the light calculations within the shader.
	m_pShaderManager->setIntValue("bUseLighting", true);

	// Our primary directional light will represent natural
	// sunlight coming from above and at an angle to the pool.
	m_pShaderManager->setVec3Value("directinalLight.direction", glm::vec3(0.0f, -1.0f, 0.2f));
	m_pShaderManager->setVec3Value("directinalLight.ambient", glm::vec3(0.55f, 0.55f, 0.55f));
	m_pShaderManager->setVec3Value("directinalLight.diffuse", glm::vec3(0.95f, 0.95f, 0.90f));
	m_pShaderManager->setVec3Value("directinalLight.specular", glm::vec3(0.70f, 0.70f, 0.68f));
	m_pShaderManager->setIntValue("directionalLight.bActive", true);

	// Here we introduce a secondary point light to provide
	// additional illumination on the opposite side of the pool.
	m_pShaderManager->setVec3Value("pointLights[0].position", glm::vec3(0.0f, 4.5f, 0.5f));
	m_pShaderManager->setVec3Value("pointLights[0].ambient", glm::vec3(0.35f, 0.35f, 0.35f));
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", glm::vec3(0.95f, 0.95f, 0.92f));
	m_pShaderManager->setVec3Value("pointLights[0].specular", glm::vec3(1.00f, 1.00f, 1.00f));
	m_pShaderManager->setIntValue("pointLights[0].bActive", true);

	// We can disable the remaining light sources becasue
	// they are not necessary for our current scene.
	m_pShaderManager->setIntValue("pointLights[1].bActive", false);
	m_pShaderManager->setIntValue("pointLights[2].bActive", false);
	m_pShaderManager->setIntValue("pointLights[3].bActive", false);
	m_pShaderManager->setIntValue("pointLights[4].bActive", false);
	m_pShaderManager->setIntValue("spotLight.bActive", false);
}
/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// Here we load and bind our textures before preparing
	// the individual shapes within out reflecting pool
	LoadSceneTextures();

	// We define how each individual material responds to light.
	DefineObjectMaterials();

	// Here we initialize our primary and secondary light source
	SetupSceneLights();

	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	// This load the plane mesh for the reflecting pool's water surface.
	m_basicMeshes->LoadPlaneMesh();

	// This will load the box mesh for the reflecting pool's stone borders.
	m_basicMeshes->LoadBoxMesh();

	// This wil load the sphere mesh for the garden's rounded bushes
	m_basicMeshes->LoadSphereMesh();

	// this will load the cylinder mesh for the stems of the ferns
	// and other vegetation throughout the garden
	m_basicMeshes->LoadCylinderMesh();

	// This will load the cone mesh for the tapered ornamental shrubs.
	m_basicMeshes->LoadConeMesh();

	// load the prism mesh for the background building's roof
	m_basicMeshes->LoadPrismMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/

	// We want to keep our textured ground visible in the normal 3D view.
	// When we switch to orthographic, we hide the ground so we can
	// focus on the reflecting pool without changing the other objects.
	if (!ViewManager::IsOrthographicProjection())
	{
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Here is where we will put tile on the ground to give it texture across the surrounding
	// surface to prevent the excessive streaching of the image.
	SetShaderTexture("ground");
	SetTextureUVScale(8.0f, 4.0f);
	SetShaderMaterial("ground");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();

	}
	// Now we need to create the rectangular water surface for the garden's reflecting pool.
	// This plane will sit slightly above the ground inside the stone borders.
	glm::vec3 waterScale = glm::vec3(4.0f, 1.0f, 7.2f);
	glm::vec3 waterPosition = glm::vec3(0.0f, 0.05f, 0.0f);

	// This scale and position the water surface slightly above the ground.
	SetTransformations(
		waterScale,
		0.0f,
		0.0f,
		0.0f,
		waterPosition
	);

	// This is where we will apply the water texture and adjust the UV scale
	// to accommodate the rectangle shape of our reflecting pool.
	SetShaderTexture("water");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("water");

	// Draw the water surface.
	m_basicMeshes->DrawPlaneMesh();

	// This creates individual stone blocks along the left side of the pool.
	// Small gaps between the blocks represent stone joints.
	const int stoneCount = 11;
	const float stoneLength = 1.44f;
	const float stoneSpacing = 1.33f;

	for (int i = 0; i < stoneCount; i++)
	{
		// This will set the dimensions for each individual stone black.
		glm::vec3 leftBorderScale = glm::vec3(0.85f, 0.25f, stoneLength);

		// This will position each stone along the left side of the pool
		float zPosition = -6.525f + (i * stoneSpacing);
		glm::vec3 leftBorderPosition = glm::vec3(-4.15f, 0.125f, zPosition);

		// This scale and position the water surface slightly above the ground.
		SetTransformations(
			leftBorderScale,
			0.0f,
			0.0f,
			0.0f,
			leftBorderPosition
		);

		// Here is where we apply our first stone texture to the individual
		// bloacks that make up the right side of our pool.
		SetShaderTexture("stone");
		SetTextureUVScale(1.0f, 1.0f);
		SetShaderMaterial("stone");

		// Draw the current stone block.
		m_basicMeshes->DrawBoxMesh();
	}
	// this will create the individual stone blocks along the right side of the pool.
	// This will use the same dimensions and spacing as the left
	for (int i = 0; i < stoneCount; i++)
	{
		// This will set the dimensions for each individual stone black.
		glm::vec3 rightBorderScale = glm::vec3(0.85f, 0.25f, stoneLength);

		// This will position each stone along the left side of the pool
		float zPosition = -6.525f + (i * stoneSpacing);
		glm::vec3 rightBorderPosition = glm::vec3(4.15f, 0.125f, zPosition);

		// This scale and position the stone blocks slightly above the water.
		SetTransformations(
			rightBorderScale,
			0.0f,
			0.0f,
			0.0f,
			rightBorderPosition
		);

		// Here we also apply the stone texture to the individual
		// blocks that make up the right side of our pool.
		SetShaderTexture("stone");
		SetTextureUVScale(1.0f, 1.0f);
		SetShaderMaterial("stone");

		// Draw the current stone block.
		m_basicMeshes->DrawBoxMesh();
	}

	// Now we need to create the front stone border across the reflecting pool.
	// Each indivisual block will give the border a more natural stone appearance.
	const int endStoneCount = 7;
	const float endStoneSpacing = 1.10f;

	for (int i = 0; i < endStoneCount; i++)
	{
		// This will set the dimensions for each front stone block.
		glm::vec3 frontBorderScale =
			glm::vec3(1.52f, 0.25f, 0.85f);
		// This will position the stones across the front edge of the pool.
		float xPosition = -3.09f + (i * endStoneSpacing);
		glm::vec3 frontBorderPosition =
			glm::vec3(xPosition, 0.150f, 7.09f);

		// This scale and position the stone blocks slightly above the water.
		SetTransformations(
			frontBorderScale,
			0.0f,
			0.0f,
			0.0f,
			frontBorderPosition
		);

		// We will apply the same stone texture to the front border
		// to maintain a consistent appearance around the pool
		SetShaderTexture("stone");
		SetTextureUVScale(1.0f, 1.0f);
		SetShaderMaterial("stone");

		// Draw the current stone block.
		m_basicMeshes->DrawBoxMesh();
	}

	// Now we need to create the back stone border for the reflecting pool.
	// We will use the same dimensions and clors as the front stone border.

	for (int i = 0; i < endStoneCount; i++)
	{
		// This will set the dimensions for each front stone block.
		glm::vec3 backBorderScale =
			glm::vec3(1.52f, 0.25f, 0.85f);
		// This will position the stones across the front edge of the pool.
		float xPosition = -3.09f + (i * endStoneSpacing);
		glm::vec3 backBorderPosition =
			glm::vec3(xPosition, 0.150f, -6.80f);

		// This scale and position the stone blocks slightly above the water.
		SetTransformations(
			backBorderScale,
			0.0f,
			0.0f,
			0.0f,
			backBorderPosition
		);

		// Here we apply the stone texture to each individual
		// Block alon the back border of out reflecting pool.
		SetShaderTexture("stone");
		SetTextureUVScale(1.0f, 1.0f);
		SetShaderMaterial("stone");

		// Draw the current stone block.
		m_basicMeshes->DrawBoxMesh();
	}
	// Create two rows of rounded bushes along the reflecting pool.
	// Reuse the sphere mech to maintian constent geometry
	const int bushCount = 7;
	const float bushSpacing = 2.05f;
	const float bushStartZ = -5.00f;
	const float bushDistanceX = 5.60f;

	// Establish Slight variations in the size of each garden bush.
	const float bushSizes[bushCount] =
	{
		1.25f, 1.18f, 1.30f, 1.15f, 1.25f, 1.28f, 1.20f
	};
	for (int i = 0; i < bushCount; i++)
	{
		float bushZ = bushStartZ + (i * bushSpacing);
		float bushSize = bushSizes[i];

		// Adjust the proportions to resemble naturally trimmed bushes.
		glm::vec3 bushScale = glm::vec3(
			bushSize,
			bushSize * 0.80f,
			bushSize * 0.95f
		);
		// Position the bushes along the left side of the pond.
		SetTransformations(
			bushScale,
			0.0f,
			i * 35.0f,
			0.0f,
			glm::vec3(-bushDistanceX, 0.45f, bushZ)
		);
		// Apply the foliage texture and increase the density of detail.
		SetShaderTexture("bushes");
		SetTextureUVScale(10.0f, 10.0f);
		SetShaderMaterial("bushes");
		
		// Position the bushes along the left side of the pond
		m_basicMeshes->DrawSphereMesh();

		// Position the bushes along the right  side of the pond.
		SetTransformations(
		bushScale,
		0.0f,
		i * 35.0f,
		0.0f,
		glm::vec3(5.60f, 0.45f, bushZ)
	);
	// Apply the foliage texture and increase the density of detail.
	SetShaderTexture("bushes");
	SetTextureUVScale(10.0f, 10.0f);
	SetShaderMaterial("bushes");

	// Position the bushes along the right side of the pond
	m_basicMeshes->DrawSphereMesh();
	}
	// Create multiple rectangular hedges extending outward
	// from both sides of the reflecting pool
	const int hedgeCount = 5;
	const float hedgeSpacing = 3.10f;
	const float hedgeStartX = 6.60f;

	// Create two rectangular hedges behind the rounded bushes
	// Reuse the box mesh to establish the trimmed hedge geometry
	glm::vec3 hedgeScale = glm::vec3(3.20f, 3.70f, 2.20f);

	for (int i = 0; i < hedgeCount; i++)
	{
		float hedgeX = hedgeStartX + (i * hedgeSpacing);

		// Postition the Large hedge on the left side of the garden.
		SetTransformations(
			hedgeScale,
			0.0f,
			0.0f,
			0.0f,
			glm::vec3(-hedgeX, 1.35f, -7.60f)
		);
		// Apply the foliage texture and hedge material.
		SetShaderTexture("hedge");
		SetTextureUVScale(4.0f, 4.0f);
		SetShaderMaterial("hedge");
		m_basicMeshes->DrawBoxMesh();

		// Position the large hedge on the right side of the garden
		SetTransformations(
			hedgeScale,
			0.0f,
			0.0f,
			0.0f,
			glm::vec3(hedgeX, 1.35f, -7.60f)
		);
		// Apply the same foliage texture and material.
		SetShaderTexture("hedge");
		SetTextureUVScale(4.0f, 4.0f);
		SetShaderMaterial("hedge");
		m_basicMeshes->DrawBoxMesh();
	}
	// Here we will create the ornamental trees on both sides
	// of our garden to given the scene more height and depth.
	const float treeDistanceX = 10.0f;
	const float treePositionZ = 1.0f;

	// Establish the dimensions of the main trunks and branches.
	glm::vec3 trunkScale = glm::vec3(0.85f, 6.90f, 0.85f);
	glm::vec3 branchScale = glm::vec3(0.30f, 2.30f, 0.30f);

	// Here we establish different proportions for the foliage
	// so the crown does not resemble a single round object.
	const int crownCount = 7;

	glm::vec3 crownScales[crownCount] =
	{
		glm::vec3(2.40f, 2.40f, 2.30f),
		glm::vec3(1.85f, 2.10f, 1.90f),
		glm::vec3(2.10f, 1.85f, 1.80f),
		glm::vec3(1.70f, 1.65f, 1.85f),
		glm::vec3(1.55f, 1.90f, 1.60f),
		glm::vec3(1.25f, 1.40f, 1.30f),
		glm::vec3(1.40f, 1.25f, 1.35f)
	};

	// Here we need to establish the individual postitons of the foliage
	// around the upper portion of the tree.
	glm::vec3 crownOffsets[crownCount] =
	{
		glm::vec3(0.00f, 6.35f, 0.00f),
		glm::vec3(-1.40f, 5.65f, 0.20f),
		glm::vec3(1.35f, 5.40f, -0.15f),
		glm::vec3(0.20f, 5.50f, 1.30f),
		glm::vec3(-0.25f, 5.75f, -1.30f),
		glm::vec3(-0.95f, 7.40f, -0.40f),
		glm::vec3(1.30f, 6.80f, 0.85f)
	};

	for (int side = -1; side <= 1; side += 2)
	{
		float treeX = side * treeDistanceX;

		// Here we will need to establish the main trunk of the tree
		// while maintaining its position above the ground.
		SetTransformations(
			trunkScale,
			0.0f,
			0.0f,
			0.0f,
			glm::vec3(treeX, 0.0f, treePositionZ)
		);
		// We need to apply the bark texture and maintain a rough wooden surface.
		SetShaderTexture("trunk");
		SetTextureUVScale(2.0f, 4.0f);
		SetShaderMaterial("trunk");
		m_basicMeshes->DrawCylinderMesh();

		// Now the left branch extending from the main trunk
		// toward the outer portion of the tree's crown.
		SetTransformations(
			branchScale,
			0.0f,
			0.0f,
			35.0f,
			glm::vec3(treeX - 0.65f, 3.90f, treePositionZ)
		);
		m_basicMeshes->DrawCylinderMesh();

		// Now wee need to create the opposing branch to support the foliage
		// on the right side of the tree.
		SetTransformations(
			branchScale,
			0.0f,
			0.0f,
			-40.0f,
			glm::vec3(treeX + 0.65f, 4.05f, treePositionZ)
		);
		m_basicMeshes->DrawCylinderMesh();

		// Here we apply the foliage texture and material
		// before rendering the individual crown sections.
		SetShaderTexture("crown");
		SetTextureUVScale(8.0f, 8.0f);
		SetShaderMaterial("crown");

		for (int i = 0; i < crownCount; i++)
		{
			// this position the foliage around the trunk and branches
			// to establish a more natural irregular crown.
			glm::vec3 crownPosition = glm::vec3(
				treeX + crownOffsets[i].x * side,
				crownOffsets[i].y + (side == 1 ? 0.20f : 0.0f),
				treePositionZ + crownOffsets[i].z
			);
			glm::vec3 individualCrownScale = crownScales[i];

			if (side == 1)
			{
				individualCrownScale.x *= 0.90f;
				individualCrownScale.y *= 1.10f;
			}
			SetTransformations(
				individualCrownScale,
				i * 5.0f,
				i * 45.0f + side * 20.0f,
				i * 3.0f,
				crownPosition
			);
			// Draw the current section of the tree's foliage.
			m_basicMeshes->DrawSphereMesh();
		}
	}
	/****************************************************************/
}
