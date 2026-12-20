///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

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

	constexpr float BOARD_START = -7.0f;
	constexpr float SQUARE_SPACING = 2.0f;

	glm::vec3 GetBoardSquareXZ(int row, int column)
	{
		return glm::vec3(
			BOARD_START + (static_cast<float>(column) * SQUARE_SPACING),
			0.0f,
			BOARD_START + (static_cast<float>(row) * SQUARE_SPACING));
	}
}

/***********************************************************
-  SceneManager()
 *
-  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
	// initialize the texture collection
	for (int i = 0; i < 16; i++)
	{
		m_textureIDs[i].tag = "/0";
		m_textureIDs[i].ID = -1;
	}
	m_loadedTextures = 0;
}

/***********************************************************
-  ~SceneManager()
 *
-  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	// clear the allocated memory
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
	// destroy the created OpenGL textures
	DestroyGLTextures();
}

/***********************************************************
-  CreateGLTexture()
 *
-  This method is used for loading textures from image files,
-  configuring the texture mapping parameters in OpenGL,
-  generating the mipmaps, and loading the read texture into
-  the next available texture slot in memory.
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
			stbi_image_free(image);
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
-  BindGLTextures()
 *
-  This method is used for binding the loaded textures to
-  OpenGL texture memory slots.  There are up to 16 slots.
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
-  DestroyGLTextures()
 *
-  This method is used for freeing the memory in all the
-  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		if (m_textureIDs[i].ID > 0)
		{
			glDeleteTextures(1, &m_textureIDs[i].ID);
			m_textureIDs[i].ID = -1;
			m_textureIDs[i].tag = "/0";
		}
	}
	m_loadedTextures = 0;
}

/***********************************************************
-  FindTextureID()
 *
-  This method is used for getting an ID for the previously
-  loaded texture bitmap associated with the passed in tag.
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
-  FindTextureSlot()
 *
-  This method is used for getting a slot index for the previously
-  loaded texture bitmap associated with the passed in tag.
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
-  FindMaterial()
 *
-  This method is used for getting a material from the previously
-  defined materials list that is associated with the passed in tag.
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
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	// Returns bFound so missing tags report false instead of always returning true.
	return(bFound);
}

/***********************************************************
-  SetTransformations()
 *
-  This method is used for setting the transform buffer
-  using the passed in transformation values.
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

	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
-  SetShaderColor()
 *
-  This method is used for setting the passed in color
-  into the shader for the next draw command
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
-  SetShaderTexture()
 *
-  This method is used for setting the texture data
-  associated with the passed in ID into the shader.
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
-  SetTextureUVScale()
 *
-  This method is used for setting the texture UV scale
-  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
-  SetShaderMaterial()
 *
-  This method is used for passing the material values
-  into the shader.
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
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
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

/***********************************************************
-  DefineObjectMaterials()
 *
-  This method is used for configuring the various material
-  settings for all of the objects within the 3D scene.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	// material for the chess pieces
	OBJECT_MATERIAL sceneMaterial;
	sceneMaterial.ambientStrength = 0.0f;
	sceneMaterial.ambientColor = glm::vec3(0.20f, 0.20f, 0.20f);
	sceneMaterial.diffuseColor = glm::vec3(0.3f, 0.3f, 0.3f);
	sceneMaterial.specularColor = glm::vec3(0.15f, 0.15f, 0.15f);
	sceneMaterial.shininess = 8.0f;
	sceneMaterial.tag = "SceneMaterial";
	m_objectMaterials.push_back(sceneMaterial);

	// Matte material for the chessboard squares
	OBJECT_MATERIAL boardMaterial;
	boardMaterial.ambientStrength = 0.10f;
	boardMaterial.ambientColor = glm::vec3(0.25f, 0.25f, 0.25f);
	boardMaterial.diffuseColor = glm::vec3(0.55f, 0.55f, 0.55f);
	boardMaterial.specularColor = glm::vec3(0.0f, 0.0f, 0.0f);
	boardMaterial.shininess = 8.0f;
	boardMaterial.tag = "BoardMaterial";
	m_objectMaterials.push_back(boardMaterial);

	OBJECT_MATERIAL backdropMaterial;
	backdropMaterial.ambientStrength = 0.05f;
	backdropMaterial.ambientColor = glm::vec3(0.25f, 0.20f, 0.25f);
	backdropMaterial.diffuseColor = glm::vec3(0.65f, 0.60f, 0.60f);
	backdropMaterial.specularColor = glm::vec3(0.0f, 0.0f, 0.0f);
	backdropMaterial.shininess = 1.0f;
	backdropMaterial.tag = "BackdropMaterial";
	m_objectMaterials.push_back(backdropMaterial);
}

/***********************************************************
-  SetupSceneLights()
 *
-  This method is called to add and configure the light
-  sources for the 3D scene.  There are up to 4 light sources
-  by default. Only 3 lights are being used here
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// Turn on custom lighting so the scene uses our light and material settings
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	m_pShaderManager->setVec3Value("lightSources[0].position", -2.0f, 4.0f, 6.0f);
	m_pShaderManager->setVec3Value("lightSources[0].ambientColor", 0.01f, 0.01f, 0.01f);
	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", 0.5f, 0.5f, 0.5f);
	m_pShaderManager->setVec3Value("lightSources[0].specularColor", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 12.0f);
	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.2f);

	m_pShaderManager->setVec3Value("lightSources[1].position", 3.0f, 4.0f, 6.0f);
	m_pShaderManager->setVec3Value("lightSources[1].ambientColor", 0.01f, 0.01f, 0.01f);
	m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", 0.25f, 0.35f, 0.8f);
	m_pShaderManager->setVec3Value("lightSources[1].specularColor", 0.4f, 0.5f, 1.0f);
	m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 22.0f);
	m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.2f);

	m_pShaderManager->setVec3Value("lightSources[2].position", 0.0f, 3.5f, 20.0f);
	m_pShaderManager->setVec3Value("lightSources[2].ambientColor", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setVec3Value("lightSources[2].diffuseColor", 0.8f, 0.8f, 0.8f);
	m_pShaderManager->setVec3Value("lightSources[2].specularColor", 0.0f, 0.0f, 0.0f);
	m_pShaderManager->setFloatValue("lightSources[2].focalStrength", 12.0f);
	m_pShaderManager->setFloatValue("lightSources[2].specularIntensity", 0.2f);
}

void SceneManager::LoadSceneTextures()
{
	/*** STUDENTS - add the code BELOW for loading the textures that ***/
	/*** will be used for mapping to objects in the 3D scene. Up to  ***/
	/*** 16 textures can be loaded per scene. Refer to the code in   ***/
	/*** the OpenGL Sample for help.                                 ***/

	// load the meshes with a local not full path call so that it builds on remote systems
	CreateGLTexture("texture/backdrop.jpg", "backGround");  //backGround texture
	CreateGLTexture("texture/pearl.jpg", "pearl"); // pearl texture
	CreateGLTexture("texture/blackpearl.jpg", "blackpearl"); // black pearl texture
	CreateGLTexture("texture/whiteSquare.jpg", "whiteSquare");  // white square texture
	CreateGLTexture("texture/blackSquare.jpg", "blackSquare"); // black square texture

	// after the texture image data is loaded into memory, the
	// loaded textures need to be bound to texture slots - there
	// are a total of 16 available slots for scene textures
	BindGLTextures();
}

/***********************************************************
-  PrepareScene()
 *
-  This method is used for preparing the 3D scene by loading
-  the shapes, textures in memory to support the 3D scene
-  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// define materials and configure lighting before drawing meshes
	DefineObjectMaterials();
	SetupSceneLights();

	// load the textures for the 3D scene
	LoadSceneTextures();
	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
}

/***********************************************************
-  RenderScene()
 *
-  This method is used for rendering the 3D scene by
-  transforming and drawing the basic 3D shapes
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
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(40.0f, 1.0f, 20.0f); // made my stage bigger

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, -0.2f, 0.0f); // set the stage slightly below the chess board

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.776f, 0.659f, 0.510f, 0.8F); // set the background closer to the original picture
	SetShaderMaterial("BackdropMaterial");
	SetTextureUVScale(8.0f, 4.0f); // repeats the grain across the 40x20 plane so it isn't blurry
	SetShaderTexture("backGround");
	m_basicMeshes->DrawPlaneMesh();
	SetTextureUVScale(1.0f, 1.0f); // reset UV scale before drawing the board squares
	/****************************************************************/
	{
		glm::vec3 scaleXYZ;
		float XrotationDegrees = 0.0f;
		float YrotationDegrees = 0.0f;
		float ZrotationDegrees = 0.0f;
		glm::vec3 positionXYZ;

		scaleXYZ = glm::vec3(1.0f, 1.0f, 1.0f);
		XrotationDegrees = 0.0f;
		YrotationDegrees = 0.0f;
		ZrotationDegrees = 0.0f;

		for (int row = 0; row < 8; ++row)
		{
			for (int column = 0; column < 8; ++column)
			{
				positionXYZ = GetBoardSquareXZ(row, column);

				SetTransformations(
					scaleXYZ,
					XrotationDegrees,
					YrotationDegrees,
					ZrotationDegrees,
					positionXYZ);

				// Alternate between black and white squares
				if ((row + column) % 2 == 0)  // checks for even or odd 
				{
					SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f); // White
					SetShaderMaterial("BoardMaterial"); // apply material before drawing
					SetShaderTexture("whiteSquare"); // loads the white square texture
				}
				else
				{
					SetShaderColor(0.1f, 0.1f, 0.1f, 1.0f); // black
					SetShaderMaterial("BoardMaterial"); // apply material before drawing
					SetShaderTexture("blackSquare"); // loads the black square texture
				}

				m_basicMeshes->DrawPlaneMesh();
			}
		}
	}

	// Reusable helper to render a multi-part chess piece at a given board square
	auto drawChessPiece = [&](int row, int column, const std::string& textureTag)
		{
			glm::vec3 squareXZ = GetBoardSquareXZ(row, column);
			float x = squareXZ.x;
			float z = squareXZ.z;

			// define body as a sphere
			scaleXYZ = glm::vec3(0.45f, 0.7625f, 0.55f);
			XrotationDegrees = 0.0f;
			YrotationDegrees = 0.0f;
			ZrotationDegrees = 0.0f;
			positionXYZ = glm::vec3(x, 0.4125f, z);
			SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			SetShaderColor(0.9f, 0.9f, 0.9f, 1.0f);
			SetShaderMaterial("SceneMaterial");
			SetTextureUVScale(1.0f, 1.0f);
			SetShaderTexture(textureTag);
			m_basicMeshes->DrawSphereMesh();

			// define neck upside-down cone. Can be cone as the body overlaps the pointy end
			scaleXYZ = glm::vec3(0.3f, 0.75f, 0.3f);
			XrotationDegrees = 180.0f; // 180 degrees on X flips the tapered cylinder upside down
			YrotationDegrees = 0.0f;
			ZrotationDegrees = 0.0f;
			positionXYZ = glm::vec3(x, 1.4125f, z);
			SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			SetShaderColor(0.9f, 0.9f, 0.9f, 1.0f);
			SetShaderMaterial("SceneMaterial");
			SetTextureUVScale(0.7f, 1.0f); // narrower radius, taller height
			SetShaderTexture(textureTag);
			m_basicMeshes->DrawConeMesh();

			// define head cylinder 
			scaleXYZ = glm::vec3(0.3f, 0.2f, 0.3f);
			XrotationDegrees = 0.0f;
			YrotationDegrees = 0.0f;
			ZrotationDegrees = 0.0f;
			positionXYZ = glm::vec3(x, 1.4125f, z);
			SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			SetShaderColor(0.9f, 0.9f, 0.9f, 1.0f);
			SetShaderMaterial("SceneMaterial");
			SetTextureUVScale(0.7f, 0.3f); // short height compared to body
			SetShaderTexture(textureTag);
			m_basicMeshes->DrawCylinderMesh();

			// define hat tapered cylinder
			scaleXYZ = glm::vec3(0.303f, 0.25f, 0.3f);
			XrotationDegrees = 0.0f;
			YrotationDegrees = 0.0f;
			ZrotationDegrees = 0.0f;
			positionXYZ = glm::vec3(x, 1.615f, z);
			SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
			SetShaderColor(0.9f, 0.9f, 0.9f, 1.0f);
			SetShaderMaterial("SceneMaterial");
			SetTextureUVScale(0.7f, 0.4f); // set to match wave spacing on the hat
			SetShaderTexture(textureTag);
			m_basicMeshes->DrawTaperedCylinderMesh();
		};

	// White pearl pieces 
	drawChessPiece(3, 3, "pearl");
	drawChessPiece(3, 4, "pearl");

	// Black pearl pieces 
	drawChessPiece(2, 2, "blackpearl");
	drawChessPiece(2, 6, "blackpearl");
}