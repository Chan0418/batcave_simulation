// geometry.cpp
#include "geometry.hpp"
#include "shader.hpp"
#include <iostream>
#include <string>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <unordered_map>

// Custom Mesh Operation: Extrusion Along Normals (Deformation)
void extrudeAlongNormals(std::vector<float>& vertices, float amount) {
	const int floatsPerVertex = 11;
	if (vertices.empty() || vertices.size() % floatsPerVertex != 0) return;

	for (size_t i = 0; i < vertices.size(); i += floatsPerVertex) {
		glm::vec3 pos(vertices[i + 0], vertices[i + 1], vertices[i + 2]);
		glm::vec3 normal(vertices[i + 3], vertices[i + 4], vertices[i + 5]);
		glm::vec3 newPos = pos + normal * amount;
		vertices[i + 0] = newPos.x;
		vertices[i + 1] = newPos.y;
		vertices[i + 2] = newPos.z;
	}
}

// Tangent Computation 

void computeTangentsForGeometry(std::vector<float>& vertices, const std::vector<unsigned int>& indices) {
	if (vertices.empty()) return;
	int floatsPerVertex = 11;
	if (vertices.size() % floatsPerVertex != 0) return;

	int vertexCount = vertices.size() / floatsPerVertex;
	std::vector<glm::vec3> tangents(vertexCount, glm::vec3(0.0f));

	// If no indices, assume triangle list 
	if (indices.empty()) {
		for (size_t i = 0; i < vertices.size(); i += floatsPerVertex * 3) {
			// Triangle: v0, v1, v2
			glm::vec3 v0(vertices[i + 0], vertices[i + 1], vertices[i + 2]);
			glm::vec3 v1(vertices[i + floatsPerVertex + 0], vertices[i + floatsPerVertex + 1], vertices[i + floatsPerVertex + 2]);
			glm::vec3 v2(vertices[i + floatsPerVertex * 2 + 0], vertices[i + floatsPerVertex * 2 + 1], vertices[i + floatsPerVertex * 2 + 2]);

			glm::vec2 uv0(vertices[i + 6], vertices[i + 7]);
			glm::vec2 uv1(vertices[i + floatsPerVertex + 6], vertices[i + floatsPerVertex + 7]);
			glm::vec2 uv2(vertices[i + floatsPerVertex * 2 + 6], vertices[i + floatsPerVertex * 2 + 7]);

			glm::vec3 edge1 = v1 - v0;
			glm::vec3 edge2 = v2 - v0;
			glm::vec2 deltaUV1 = uv1 - uv0;
			glm::vec2 deltaUV2 = uv2 - uv0;

			float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y + 1e-6f);
			glm::vec3 tangent;
			tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
			tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
			tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);

			int idx0 = i / floatsPerVertex;
			int idx1 = idx0 + 1;
			int idx2 = idx0 + 2;
			if (idx2 < vertexCount) {
				tangents[idx0] += tangent;
				tangents[idx1] += tangent;
				tangents[idx2] += tangent;
			}
		}
	}
	else {
		// Indexed geometry
		for (size_t i = 0; i < indices.size(); i += 3) {
			unsigned int i0 = indices[i];
			unsigned int i1 = indices[i + 1];
			unsigned int i2 = indices[i + 2];

			glm::vec3 v0(
				vertices[i0 * floatsPerVertex + 0],
				vertices[i0 * floatsPerVertex + 1],
				vertices[i0 * floatsPerVertex + 2]
			);
			glm::vec3 v1(
				vertices[i1 * floatsPerVertex + 0],
				vertices[i1 * floatsPerVertex + 1],
				vertices[i1 * floatsPerVertex + 2]
			);
			glm::vec3 v2(
				vertices[i2 * floatsPerVertex + 0],
				vertices[i2 * floatsPerVertex + 1],
				vertices[i2 * floatsPerVertex + 2]
			);

			glm::vec2 uv0(vertices[i0 * floatsPerVertex + 6], vertices[i0 * floatsPerVertex + 7]);
			glm::vec2 uv1(vertices[i1 * floatsPerVertex + 6], vertices[i1 * floatsPerVertex + 7]);
			glm::vec2 uv2(vertices[i2 * floatsPerVertex + 6], vertices[i2 * floatsPerVertex + 7]);

			glm::vec3 edge1 = v1 - v0;
			glm::vec3 edge2 = v2 - v0;
			glm::vec2 deltaUV1 = uv1 - uv0;
			glm::vec2 deltaUV2 = uv2 - uv0;

			float f = 1.0f / (deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y + 1e-6f);
			glm::vec3 tangent;
			tangent.x = f * (deltaUV2.y * edge1.x - deltaUV1.y * edge2.x);
			tangent.y = f * (deltaUV2.y * edge1.y - deltaUV1.y * edge2.y);
			tangent.z = f * (deltaUV2.y * edge1.z - deltaUV1.y * edge2.z);

			tangents[i0] += tangent;
			tangents[i1] += tangent;
			tangents[i2] += tangent;
		}
	}

	for (int i = 0; i < vertexCount; i++) {
		glm::vec3 t = glm::normalize(tangents[i]);
		vertices[i * floatsPerVertex + 8] = t.x;
		vertices[i * floatsPerVertex + 9] = t.y;
		vertices[i * floatsPerVertex + 10] = t.z;
	}
}


// Geometry Implementation

void Geometry::init(const std::vector<float>& vertices, const std::vector<unsigned int>& indices) {
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);

	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

	if (!indices.empty()) {
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
	}

	// STRIDE = 11 floats (pos3 + normal3 + uv2 + tangent3)
	int stride = 11 * sizeof(float);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, (void*)(8 * sizeof(float))); // tangent
	glEnableVertexAttribArray(3);

	glBindVertexArray(0);
	indexCount = indices.size();
}

void Geometry::render() {
	if (VAO == 0) return;
	glBindVertexArray(VAO);
	if (indexCount > 0) {
		glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
	}
	else {
		// Fallback: assume vertices are in triangle list (3 vertices per triangle)
		int vertexCount = 0;
		glBindBuffer(GL_ARRAY_BUFFER, VBO);
		GLint size;
		glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
		vertexCount = size / sizeof(float) / 11;
		glDrawArrays(GL_TRIANGLES, 0, vertexCount);
	}
}

void Geometry::cleanup() {
	if (VAO) glDeleteVertexArrays(1, &VAO);
	if (VBO) glDeleteBuffers(1, &VBO);
	if (EBO) glDeleteBuffers(1, &EBO);
}


// Geometry Generators 

glm::vec3 computeNormal(const glm::vec3& v1, const glm::vec3& v2, const glm::vec3& v3) {
	glm::vec3 edge1 = v2 - v1;
	glm::vec3 edge2 = v3 - v1;
	return glm::normalize(glm::cross(edge1, edge2));
}

void addCircle(GeometryData& data, float radius, float x, float y, float z, float uScale, float vScale, bool flipNormals, float uvScale) {
	const int segments = 64;
	glm::vec3 center = { x, y, z };
	glm::vec3 normal = flipNormals ? glm::vec3(0.0f, -1.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

	data.vertices.insert(data.vertices.end(), {
		center.x, center.y, center.z,
		normal.x, normal.y, normal.z,
		0.5f * uvScale, 0.5f * uvScale,
		0.0f, 0.0f, 1.0f  // tangent placeholder
		});
	unsigned int centerIndex = data.vertexOffset++;

	std::vector<unsigned int> rimIndices;
	for (int i = 0; i <= segments; ++i) {
		float angle = glm::radians(360.0f * i / float(segments));
		float dx = radius * cos(angle);
		float dz = radius * sin(angle);

		float u = (0.5f * (1.0f + cos(angle))) * uvScale;
		float v = (0.5f * (1.0f + sin(angle))) * uvScale;

		data.vertices.insert(data.vertices.end(), {
			x + dx, y, z + dz,
			normal.x, normal.y, normal.z,
			u, v,
			0.0f, 0.0f, 1.0f  // tangent placeholder
			});
		rimIndices.push_back(data.vertexOffset++);
	}

	for (int i = 0; i < segments; ++i) {
		data.indices.push_back(centerIndex);
		data.indices.push_back(rimIndices[i]);
		data.indices.push_back(rimIndices[i + 1]);
	}
}

void addBox(GeometryData& data, const glm::vec3& center, const glm::vec3& size, float uvScale) {
	float hx = size.x * 0.5f;
	float hy = size.y * 0.5f;
	float hz = size.z * 0.5f;

	std::vector<glm::vec3> corners = {
		{ center.x - hx, center.y - hy, center.z - hz },
		{ center.x + hx, center.y - hy, center.z - hz },
		{ center.x + hx, center.y + hy, center.z - hz },
		{ center.x - hx, center.y + hy, center.z - hz },
		{ center.x - hx, center.y - hy, center.z + hz },
		{ center.x + hx, center.y - hy, center.z + hz },
		{ center.x + hx, center.y + hy, center.z + hz },
		{ center.x - hx, center.y + hy, center.z + hz }
	};

	struct Quad {
		glm::vec3 p[4];
		glm::vec2 uv[4];
		glm::vec3 normal;
	};

	std::vector<Quad> faces = {
		{ { corners[0], corners[1], corners[2], corners[3] },{ { 0,0 },{ 1,0 },{ 1,1 },{ 0,1 } },{ 0,0,-1 } },
		{ { corners[5], corners[4], corners[7], corners[6] },{ { 0,0 },{ 1,0 },{ 1,1 },{ 0,1 } },{ 0,0,1 } },
		{ { corners[4], corners[0], corners[3], corners[7] },{ { 0,0 },{ 1,0 },{ 1,1 },{ 0,1 } },{ -1,0,0 } },
		{ { corners[1], corners[5], corners[6], corners[2] },{ { 0,0 },{ 1,0 },{ 1,1 },{ 0,1 } },{ 1,0,0 } },
		{ { corners[0], corners[4], corners[5], corners[1] },{ { 0,0 },{ 1,0 },{ 1,1 },{ 0,1 } },{ 0,-1,0 } },
		{ { corners[3], corners[2], corners[6], corners[7] },{ { 0,0 },{ 1,0 },{ 1,1 },{ 0,1 } },{ 0,1,0 } }
	};

	for (auto& face : faces) {
		glm::vec3 n = face.normal;
		for (int i = 0; i < 4; ++i) {
			glm::vec2 uv = face.uv[i] * uvScale;
			data.vertices.insert(data.vertices.end(), {
				face.p[i].x, face.p[i].y, face.p[i].z,
				n.x, n.y, n.z,
				uv.x, uv.y,
				0.0f, 0.0f, 1.0f  // tangent placeholder
				});
		}

		unsigned int base = data.vertexOffset;
		data.indices.insert(data.indices.end(), {
			base + 0, base + 1, base + 2,
			base + 0, base + 2, base + 3
			});
		data.vertexOffset += 4;
	}
}

void addCylinder(GeometryData& data, float radius, float x, float y, float z, float height, int segments, float uvScale, bool generateCaps) {
	std::vector<float>& vertices = data.vertices;
	std::vector<unsigned int>& indices = data.indices;
	unsigned int& vertexOffset = data.vertexOffset;

	float halfHeight = height * 0.5f;
	float bottomY = y - halfHeight;
	float topY = y + halfHeight;

	unsigned int topStart = vertexOffset;
	unsigned int bottomStart = vertexOffset;

	if (generateCaps) {
		vertices.insert(vertices.end(), { x, topY, z, 0,1,0, 0.5f * uvScale, 0.5f * uvScale, 0,0,1 });
		vertexOffset++;
		for (int i = 0; i <= segments; ++i) {
			float a = glm::radians(i * 360.0f / segments);
			float dx = radius * cos(a), dz = radius * sin(a);
			glm::vec2 uv = glm::vec2((dx / radius) * 0.5f + 0.5f, (dz / radius) * 0.5f + 0.5f) * uvScale;
			vertices.insert(vertices.end(), { x + dx, topY, z + dz, 0,1,0, uv.x, uv.y, 0,0,1 });
		}
		topStart++;
		bottomStart = vertexOffset;
		vertexOffset += segments + 1;

		vertices.insert(vertices.end(), { x, bottomY, z, 0,-1,0, 0.5f * uvScale, 0.5f * uvScale, 0,0,1 });
		vertexOffset++;
		for (int i = 0; i <= segments; ++i) {
			float a = glm::radians(i * 360.0f / segments);
			float dx = radius * cos(a), dz = radius * sin(a);
			glm::vec2 uv = glm::vec2((dx / radius) * 0.5f + 0.5f, (dz / radius) * 0.5f + 0.5f) * uvScale;
			vertices.insert(vertices.end(), { x + dx, bottomY, z + dz, 0,-1,0, uv.x, uv.y, 0,0,1 });
		}
		vertexOffset += segments + 1;
	}

	for (int i = 0; i < segments; ++i) {
		int next = (i + 1) % segments;
		float a1 = glm::radians(i * 360.0f / segments);
		float a2 = glm::radians(next * 360.0f / segments);

		glm::vec3 bl = { x + radius * cos(a1), bottomY, z + radius * sin(a1) };
		glm::vec3 br = { x + radius * cos(a2), bottomY, z + radius * sin(a2) };
		glm::vec3 tr = { x + radius * cos(a2), topY, z + radius * sin(a2) };
		glm::vec3 tl = { x + radius * cos(a1), topY, z + radius * sin(a1) };

		glm::vec3 n = glm::normalize(glm::vec3(cos(a1), 0, sin(a1)));
		float u1 = (float)i / segments * uvScale;
		float u2 = (float)(i + 1) / segments * uvScale;
		float vBot = 0.0f;
		float vTop = (height / radius) * uvScale;

		vertices.insert(vertices.end(), {
			bl.x,bl.y,bl.z, n.x,n.y,n.z, u1,vBot, 0,0,1,
			br.x,br.y,br.z, n.x,n.y,n.z, u2,vBot, 0,0,1,
			tr.x,tr.y,tr.z, n.x,n.y,n.z, u2,vTop, 0,0,1,
			tl.x,tl.y,tl.z, n.x,n.y,n.z, u1,vTop, 0,0,1
			});

		unsigned int base = vertexOffset;
		vertexOffset += 4;
		indices.insert(indices.end(), {
			base + 0, base + 1, base + 2,
			base + 0, base + 2, base + 3
			});
	}

	if (generateCaps) {
		unsigned int topRim = topStart;
		unsigned int botRim = bottomStart + 1;
		for (int i = 0; i < segments; ++i) {
			indices.push_back(topStart - 1); indices.push_back(topRim + i); indices.push_back(topRim + (i + 1) % segments);
			indices.push_back(botRim + i); indices.push_back(bottomStart); indices.push_back(botRim + (i + 1) % segments);
		}
	}
}

void addCone(GeometryData& data, float radius, float height, int segments, float uvScale, bool generateBase) {
	std::vector<float>& vertices = data.vertices;
	std::vector<unsigned int>& indices = data.indices;
	unsigned int& vertexOffset = data.vertexOffset;

	float halfHeight = height * 0.5f;
	glm::vec3 tip = glm::vec3(0.0f, halfHeight, 0.0f);
	glm::vec3 baseCenter = glm::vec3(0.0f, -halfHeight, 0.0f);

	// Precompute rim vertices for the SIDE 
	std::vector<unsigned int> sideRimIndices;
	for (int i = 0; i <= segments; ++i) {
		float angle = glm::radians(360.0f * i / float(segments));
		float x = radius * cos(angle);
		float z = radius * sin(angle);
		float y = -halfHeight;

		// Normal for the cone side 
		glm::vec3 radial = glm::vec3(x, 0.0f, z);
		float slant = sqrt(radius * radius + height * height);
		glm::vec3 sideNormal = glm::normalize(glm::vec3(
			(x / radius) * (height / slant),
			(radius / slant),
			(z / radius) * (height / slant)
		));

		// UV: U = angular position (supports tiling), V = 0 at base
		float u = (static_cast<float>(i) / segments) * uvScale;
		float v = 0.0f;

		vertices.insert(vertices.end(), {
			x, y, z,
			sideNormal.x, sideNormal.y, sideNormal.z,
			u, v,
			0.0f, 0.0f, 1.0f
			});
		sideRimIndices.push_back(vertexOffset++);
	}

	// Generate side triangles: each gets its OWN tip vertex
	for (int i = 0; i < segments; ++i) {
		unsigned int i0 = sideRimIndices[i];
		unsigned int i1 = sideRimIndices[i + 1];

		// Compute face normal for flat shading 
		glm::vec3 v0 = glm::vec3(vertices[i0 * 11], vertices[i0 * 11 + 1], vertices[i0 * 11 + 2]);
		glm::vec3 v1 = glm::vec3(vertices[i1 * 11], vertices[i1 * 11 + 1], vertices[i1 * 11 + 2]);
		glm::vec3 faceNormal = glm::normalize(glm::cross(v0 - tip, v1 - tip));

		// Tip UV: match the angular U of this triangle's start
		float u_tip = (static_cast<float>(i) / segments) * uvScale;
		float v_tip = 1.0f; // tip = top of texture

		// Add unique tip vertex for this triangle
		unsigned int tipIndex = vertexOffset++;
		vertices.insert(vertices.end(), {
			tip.x, tip.y, tip.z,
			faceNormal.x, faceNormal.y, faceNormal.z,
			u_tip, v_tip,
			0.0f, 0.0f, 1.0f
			});

		// Triangle: tip → rim[i] → rim[i+1]
		indices.push_back(tipIndex);
		indices.push_back(i0);
		indices.push_back(i1);
	}

	// Generate base 
	if (generateBase) {
		// Base center
		unsigned int baseCenterIndex = vertexOffset++;
		vertices.insert(vertices.end(), {
			baseCenter.x, baseCenter.y, baseCenter.z,
			0.0f, -1.0f, 0.0f, // downward normal
			0.5f * uvScale, 0.5f * uvScale, // center of UV
			0.0f, 0.0f, 1.0f
			});

		// Base rim
		for (int i = 0; i < segments; ++i) {
			float angle0 = glm::radians(360.0f * i / float(segments));
			float angle1 = glm::radians(360.0f * (i + 1) / float(segments));

			float x0 = radius * cos(angle0);
			float z0 = radius * sin(angle0);
			float x1 = radius * cos(angle1);
			float z1 = radius * sin(angle1);

			// UVs for base: map disk to [0,1]x[0,1] centered at (0.5,0.5)
			float u0 = (0.5f + 0.5f * cos(angle0)) * uvScale;
			float v0 = (0.5f + 0.5f * sin(angle0)) * uvScale;
			float u1 = (0.5f + 0.5f * cos(angle1)) * uvScale;
			float v1 = (0.5f + 0.5f * sin(angle1)) * uvScale;

			// Vertex 0 (reuse order for triangle)
			unsigned int v0Idx = vertexOffset++;
			vertices.insert(vertices.end(), {
				x0, baseCenter.y, z0,
				0.0f, -1.0f, 0.0f,
				u0, v0,
				0.0f, 0.0f, 1.0f
				});

			// Vertex 1
			unsigned int v1Idx = vertexOffset++;
			vertices.insert(vertices.end(), {
				x1, baseCenter.y, z1,
				0.0f, -1.0f, 0.0f,
				u1, v1,
				0.0f, 0.0f, 1.0f
				});

			// Triangle: center → v1 → v0 
			indices.push_back(baseCenterIndex);
			indices.push_back(v1Idx);
			indices.push_back(v0Idx);
		}
	}
}


// Ring Generator (for sunroof)

void addRing(GeometryData& data, float outerRadius, float innerRadius, int segments, float uvScale, bool flipNormals) {
	if (outerRadius <= innerRadius) return;

	glm::vec3 normal = flipNormals ? glm::vec3(0.0f, -1.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

	std::vector<unsigned int> outerIndices;
	std::vector<unsigned int> innerIndices;

	for (int i = 0; i <= segments; ++i) {
		float angle = glm::radians(360.0f * i / float(segments));
		float c = cos(angle), s = sin(angle);

		// Outer vertex
		float ox = outerRadius * c;
		float oz = outerRadius * s;

		// UV: U = angle normalized to [0,1], V = radius normalized from inner to outer
		float u = static_cast<float>(i) / segments; // or angle / (2*PI)
		float v = 1.0f; // outer edge

		data.vertices.insert(data.vertices.end(), {
			ox, 0.0f, oz,
			normal.x, normal.y, normal.z,
			u, v,  // <-- Correct UV for outer ring
			0.0f, 0.0f, 1.0f
			});
		outerIndices.push_back(data.vertexOffset++);

		// Inner vertex
		float ix = innerRadius * c;
		float iz = innerRadius * s;

		u = static_cast<float>(i) / segments; // same angle
		v = 0.0f; // inner edge

		data.vertices.insert(data.vertices.end(), {
			ix, 0.0f, iz,
			normal.x, normal.y, normal.z,
			u, v,  // <-- Correct UV for inner ring
			0.0f, 0.0f, 1.0f
			});
		innerIndices.push_back(data.vertexOffset++);
	}

	for (int i = 0; i < segments; ++i) {
		unsigned int o0 = outerIndices[i];
		unsigned int o1 = outerIndices[i + 1];
		unsigned int i0 = innerIndices[i];
		unsigned int i1 = innerIndices[i + 1];

		data.indices.insert(data.indices.end(), {
			o0, i0, i1,
			o0, i1, o1
			});
	}
}

// Add to geometry.cpp
void addSphere(GeometryData& data, float radius, int hSegments, int vSegments, float uvScale) {
	for (int i = 0; i <= vSegments; ++i) {
		float v = (float)i / vSegments;
		float theta = v * glm::pi<float>(); // 0 to π
		float sinTheta = sin(theta);
		float cosTheta = cos(theta);

		for (int j = 0; j <= hSegments; ++j) {
			float u = (float)j / hSegments;
			float phi = u * 2.0f * glm::pi<float>(); // 0 to 2π
			float sinPhi = sin(phi);
			float cosPhi = cos(phi);

			glm::vec3 pos = glm::vec3(
				cosPhi * sinTheta,
				cosTheta,
				sinPhi * sinTheta
			) * radius;

			glm::vec3 normal = glm::normalize(pos);
			glm::vec2 uv = glm::vec2(u * uvScale, v * uvScale);

			data.vertices.insert(data.vertices.end(), {
				pos.x, pos.y, pos.z,
				normal.x, normal.y, normal.z,
				uv.x, uv.y,
				1.0f, 0.0f, 0.0f // tangent (placeholder)
				});
			data.vertexOffset++;
		}
	}

	// Generate indices
	for (int i = 0; i < vSegments; ++i) {
		for (int j = 0; j < hSegments; ++j) {
			unsigned int a = i * (hSegments + 1) + j;
			unsigned int b = a + hSegments + 1;
			data.indices.insert(data.indices.end(), {
				a, b, a + 1,
				b, b + 1, a + 1
				});
		}
	}
}


// Shape Creators (CALL TANGENT COMPUTE)

Geometry createCube(float width, float height, float depth, float uvScale) {
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	GeometryData data{ vertices, indices, vertexOffset };
	addBox(data, { 0,0,0 }, { width, height, depth }, uvScale);
	computeTangentsForGeometry(data.vertices, data.indices);
	Geometry geo;
	geo.init(data.vertices, data.indices);
	return geo;
}

Geometry createCube(float size, float uvScale) {
	return createCube(size, size, size, uvScale);
}

Geometry createCylinder(float radius, float height, int segments, float uvScale, bool generateCaps) {
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	GeometryData data{ vertices, indices, vertexOffset };
	addCylinder(data, radius, 0, 0, 0, height, segments, uvScale, generateCaps);
	computeTangentsForGeometry(data.vertices, data.indices);
	Geometry geo;
	geo.init(data.vertices, data.indices);
	return geo;
}

Geometry createCircle(float radius, float uvScale, bool flipNormals) {
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	GeometryData data{ vertices, indices, vertexOffset };
	addCircle(data, radius, 0, 0, 0, 1.0f, 1.0f, flipNormals, uvScale);
	computeTangentsForGeometry(data.vertices, data.indices);
	Geometry geo;
	geo.init(data.vertices, data.indices);
	return geo;
}

Geometry createCone(float radius, float height, int segments, float uvScale, bool generateBase) {
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	GeometryData data{ vertices, indices, vertexOffset };
	addCone(data, radius, height, segments, uvScale, generateBase);
	computeTangentsForGeometry(data.vertices, data.indices);
	Geometry geo;
	geo.init(data.vertices, data.indices);
	return geo;
}

Geometry createRing(float outerRadius, float innerRadius, int segments, float uvScale, bool flipNormals) {
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	GeometryData data{ vertices, indices, vertexOffset };
	addRing(data, outerRadius, innerRadius, segments, uvScale, flipNormals);
	computeTangentsForGeometry(data.vertices, data.indices);
	Geometry geo;
	geo.init(data.vertices, data.indices);
	return geo;
}

Geometry createSphere(float radius, int hSegments, int vSegments, float uvScale) {
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	GeometryData data{ vertices, indices, vertexOffset };
	addSphere(data, radius, hSegments, vSegments, uvScale);
	computeTangentsForGeometry(data.vertices, data.indices);
	Geometry geo;
	geo.init(data.vertices, data.indices);
	return geo;
}

Geometry createSphereLOD(float radius, int hSeg, int vSeg, float uvScale) {
	return createSphere(radius, hSeg, vSeg, uvScale);
}


// PropSystem Implementation

PropInstance& PropSystem::addProp(const std::string& name, Geometry&& geo,
	const glm::vec3& pos, const glm::vec3& scl,
	const glm::quat& rot, int parentId) {
	props.push_back({
		std::move(geo),
		pos, scl, rot,
		name,
		parentId,
		0, false
		});
	return props.back();
}

void PropSystem::updateTransforms() {
	worldTransforms.resize(props.size());
	for (size_t i = 0; i < props.size(); ++i) {
		auto& p = props[i];
		glm::mat4 local = glm::translate(glm::mat4(1.0f), p.position)
			* glm::mat4_cast(p.rotation)
			* glm::scale(glm::mat4(1.0f), p.scale);
		if (p.parentId >= 0 && p.parentId < (int)props.size()) {
			worldTransforms[i] = worldTransforms[p.parentId] * local;
		}
		else {
			worldTransforms[i] = local;
		}
	}
}

// In PropSystem::renderAll (geometry.cpp)
void PropSystem::renderAll(Shader& shader, float time, GLuint whiteTex, GLuint flatNormal, GLuint blackTex, const glm::vec3& cameraPos) {
	for (size_t i = 0; i < props.size(); ++i) {
		// === LOD SELECTION ===
		Geometry* drawMesh = &props[i].geometry;
		if (!props[i].lodMeshes.empty()) {
			float dist = glm::distance(cameraPos, props[i].position);
			drawMesh = &props[i].lodMeshes.back();
			for (size_t j = 0; j < props[i].lodDistances.size(); ++j) {
				if (dist < props[i].lodDistances[j]) {
					drawMesh = &props[i].lodMeshes[j];
					break;
				}
			}
		}
		// === HIGHLIGHT SELECTED OBJECT ===
		bool isSelected = (static_cast<int>(i) == selectedPropIndex);
		if (isSelected) {
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			glLineWidth(2.5f);
		}
		else {
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		}

		shader.SetMat4("model", worldTransforms[i]);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, props[i].textureID);
		glActiveTexture(GL_TEXTURE1);
		const auto& maps = props[i].surfaceMaps;
		glBindTexture(GL_TEXTURE_2D, maps.specular ? maps.specular : whiteTex);
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, maps.normal ? maps.normal : (props[i].normalTextureID ? props[i].normalTextureID : flatNormal));
		glActiveTexture(GL_TEXTURE3);
		GLuint emitTex = props[i].emissionTextureID ? props[i].emissionTextureID : blackTex;
		glBindTexture(GL_TEXTURE_2D, emitTex);

		glActiveTexture(GL_TEXTURE5);
		glBindTexture(GL_TEXTURE_2D, maps.occlusion ? maps.occlusion : whiteTex);
		glActiveTexture(GL_TEXTURE6);
		glBindTexture(GL_TEXTURE_2D, maps.roughness ? maps.roughness : whiteTex);
		glActiveTexture(GL_TEXTURE7);
		glBindTexture(GL_TEXTURE_2D, maps.metalness ? maps.metalness : blackTex);
		shader.SetBool("mappedSurface", maps.normal != 0);
		shader.SetBool("roughnessMapped", maps.roughness != 0);
		shader.SetBool("rockSurface", props[i].name == "wall" || props[i].name == "ceiling");
		shader.SetBool("isAnimated", props[i].isAnimated);
		if (props[i].isAnimated) {
			shader.SetFloat("time", time);
		}

		drawMesh->render();

		// Reset polygon mode
		if (isSelected) {
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		}
	}
}
void PropSystem::renderSubset(const std::vector<int>& indices, Shader& shader, float time,
	GLuint albedoTex, GLuint normalTex, GLuint aoTex) {
	for (int idx : indices) {
		if (idx < 0 || idx >= (int)props.size()) continue;
		shader.SetMat4("model", worldTransforms[idx]);
		glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, albedoTex);
		glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, albedoTex); // or createSolidTexture(255,255,255)
		glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, normalTex);
		glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, aoTex);
		props[idx].geometry.render();
	}
}
