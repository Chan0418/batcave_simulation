#include "scene.hpp"
#include <glm/gtc/constants.hpp>
#include <iostream>

void BuildBatcave(PropSystem& cave, GLuint wallTex, GLuint structureTex, GLuint waterTex, GLuint punchingBagTex, GLuint tableTopTex, GLuint crateTex, GLuint whiteTex, GLuint blackTex) {
	// Environment
	GeometryData ceilingMesh;
	addRing(ceilingMesh, 20.5f, 4.0f, 120, 1.0f, true);
	for (std::size_t i = 0; i < ceilingMesh.vertices.size(); i += 11) {
		ceilingMesh.vertices[i + 6] = ceilingMesh.vertices[i] / 6.0f;
		ceilingMesh.vertices[i + 7] = ceilingMesh.vertices[i + 2] / 6.0f;
	}
	computeTangentsForGeometry(ceilingMesh.vertices, ceilingMesh.indices);
	Geometry ceilingGeometry;
	ceilingGeometry.init(ceilingMesh.vertices, ceilingMesh.indices);
	auto& ceiling = cave.addProp("ceiling", std::move(ceilingGeometry), { 0.0f, 8.0f, 0.0f });
	ceiling.textureID = wallTex;
	ceiling.bounds = BoundingBox(
		glm::vec3(-21.0f, 7.9f, -21.0f),
		glm::vec3(21.0f, 8.1f, 21.0f)
	);
	ceiling.hasCustomBounds = true;

	float wallHeight = 13.0f;
	float wallY = (-5.0f + 8.0f) * 0.5f; // center at 1.5f

	// Generate raw vertex data for cylinder
	std::vector<float> vertices;
	std::vector<unsigned int> indices;
	unsigned int vertexOffset = 0;
	GeometryData data{ vertices, indices, vertexOffset };
	addCylinder(data, 20.0f, 0, 0, 0, wallHeight, 120, 1.0f, false);

	// Apply subtle extrusion for rock-like appearance
	extrudeAlongNormals(data.vertices, 0.15f);
	// Tile by roughly six world units in both directions and light the inside face.
	for (std::size_t i = 0; i < data.vertices.size(); i += 11) {
		data.vertices[i + 6] *= 21.0f;
		data.vertices[i + 7] *= 20.0f / 6.0f;
		const glm::vec2 inward = -glm::normalize(glm::vec2(data.vertices[i], data.vertices[i + 2]));
		data.vertices[i + 3] = inward.x;
		data.vertices[i + 5] = inward.y;
	}

	// Recompute tangents
	computeTangentsForGeometry(data.vertices, data.indices);

	// Create Geometry
	Geometry extrudedWall;
	extrudedWall.init(data.vertices, data.indices);

	// Add to scene
	auto& wall = cave.addProp("wall", std::move(extrudedWall), { 0.0f, wallY, 0.0f });
	wall.textureID = wallTex;
	wall.bounds = BoundingBox(
		glm::vec3(-21.0f, -5.0f, -21.0f),
		glm::vec3(21.0f, 8.0f, 21.0f)
	);
	wall.hasCustomBounds = true;


	auto& water = cave.addProp("water", createCircle(20.5f, 1.0f, true), { 0.0f, -5.0f, 0.0f });
	water.textureID = waterTex;
	water.isAnimated = true;
	water.bounds = BoundingBox(
		glm::vec3(-21.0f, -5.1f, -21.0f),
		glm::vec3(21.0f, -4.9f, 21.0f)
	);
	water.hasCustomBounds = true;

	// Platforms
	cave.addProp("upper_platform", createCylinder(8.0f, 0.2f, 32, 5.0f, true), { -3.5f, -0.1f, 1.0f }).textureID = structureTex;
	cave.addProp("lower_platform", createCylinder(6.0f, 0.2f, 32, 4.0f, true), { 14.0f, -3.0f, 1.0f }).textureID = structureTex;

	// Lighting
	{
		float coneRadius = 0.7f;
		float coneHeight = 1.4f;
		int segments = 32;
		float uvScale = 16.0f;
		float chainLength = 1.5f;
		float chainRadius = 0.04f;

		const float ceilingTopY = 8.0f;
		const float ringRadius = 20.0f;

		// Spotlight
		auto addSpotlight = [&](const std::string& nameSuffix, float angleDeg) {
			float angle = glm::radians(angleDeg);
			glm::vec3 attachPoint = glm::vec3(
				cos(angle) * (ringRadius - 2.0f),
				ceilingTopY,
				sin(angle) * (ringRadius - 2.0f)
			);

			// Chain
			auto& chain = cave.addProp("spot_chain_" + nameSuffix,
				createCylinder(chainRadius, chainLength, 16, 1.0f, false),
				attachPoint + glm::vec3(0.0f, -chainLength * 0.5f, 0.0f),
				{ 1,1,1 }, {}, -1);
			chain.textureID = structureTex;
			int chainId = cave.props.size() - 1;

			// Cone
			float localY = -chainLength * 0.5f - coneHeight * 0.5f;
			auto& cone = cave.addProp("spot_housing_" + nameSuffix,
				createCone(coneRadius, coneHeight, segments, uvScale, true),
				glm::vec3(0.0f, localY, 0.0f),
				{ 1,1,1 }, {}, chainId);
			cone.textureID = tableTopTex;
			};

		// Add 4 spotlights
		addSpotlight("1", 45.0f);
		addSpotlight("2", 135.0f);
		addSpotlight("3", 225.0f);
		addSpotlight("4", 315.0f);
	}

	// Stalactites
	{
		float ceilingTopY = 7.0f;
		std::vector<glm::vec3> stalactitePositions = {
			{ 10.0f, ceilingTopY, 8.0f },
			{ -8.0f, ceilingTopY, 5.0f },
			{ 5.0f, ceilingTopY, -10.0f },
			{ -12.0f, ceilingTopY, -3.0f },
			{ 0.0f, ceilingTopY, -15.0f },
			{ 15.0f, ceilingTopY, 0.0f },
			{ -5.0f, ceilingTopY, 12.0f },
			{ 8.0f, ceilingTopY, -8.0f }
		};

		for (int i = 0; i < stalactitePositions.size(); ++i) {
			float radius = 0.2f + 0.1f * (i % 3);
			float height = 2.0f + 0.5f * (i % 2);
			float uvScale = 8.0f;

			// Create LOD variants using your new createCone (or createSphereLOD if needed)
			Geometry high = createCone(radius, height, 24, uvScale, false);
			Geometry medium = createCone(radius, height, 12, uvScale, false);
			Geometry low = createCone(radius, height, 6, uvScale, false);

			auto& stalactite = cave.addProp("stalactite_" + std::to_string(i + 1),
				std::move(high), // default = high detail
				stalactitePositions[i]
			);
			stalactite.lodMeshes = { std::move(high), std::move(medium), std::move(low) };
			stalactite.lodDistances = { 8.0f, 16.0f }; // switch at 8m and 16m
			stalactite.rotation = glm::quat(glm::vec3(glm::radians(180.0f), 0.0f, 0.0f));
			stalactite.textureID = wallTex;
		}
	}

	// Stairs
	for (int i = 0; i < 8; ++i) {
		float y = -3.0f + i * (3.0f / 8.0f);
		float x = 8.0f - 0.25f - i * 0.5f;
		cave.addProp("step_" + std::to_string(i), createCube(0.5f, 3.0f / 8.0f, 2.0f), { x, y, 0.0f }).textureID = structureTex;
	}

	// Bridge
	int bridgeId = cave.props.size();
	cave.addProp("bridge_base", createCube(2.0f, 0.2f, 12.0f), { 14.0f, -3.0f, -10.0f }).textureID = structureTex;
	cave.addProp("bridge_rail_left", createCube(0.05f, 0.8f, 11.0f), { -1.05f, 0.5f, 0.0f }, { 1,1,1 }, {}, bridgeId).textureID = structureTex;
	cave.addProp("bridge_rail_right", createCube(0.05f, 0.8f, 11.0f), { 1.05f, 0.5f, 0.0f }, { 1,1,1 }, {}, bridgeId).textureID = structureTex;

	// ELEVATOR ENTRANCE (near bridge)
	{
		glm::vec3 elevatorPos = glm::vec3(14.0f, -3.0f, -14.0f); // just outside bridge

		// Shaft (vertical tunnel in wall)
		auto& shaft = cave.addProp("elevator_shaft",
			createCylinder(1.2f, 20.0f, 32, 1.0f, false), // tall cylinder
			elevatorPos + glm::vec3(0.0f, 10.0f, 0.0f)    // centered at y=7
		);
		shaft.textureID = wallTex;
		shaft.hasCustomBounds = true;
		shaft.bounds = BoundingBox(
			elevatorPos + glm::vec3(-1.3f, -10.0f, -1.3f),
			elevatorPos + glm::vec3(1.3f, 10.0f, 1.3f)
		);

		// Elevator platform (floor of the elevator car)
		auto& platform = cave.addProp("elevator_platform",
			createCylinder(1.2f, 0.2f, 32, 1.0f, true),
			elevatorPos
		);
		platform.textureID = tableTopTex;
		platform.hasCustomBounds = true;
		platform.bounds = BoundingBox(
			elevatorPos + glm::vec3(-1.1f, -0.1f, -1.1f),
			elevatorPos + glm::vec3(1.1f, 0.0f, 1.1f)
		);

		// Elevator doors — placed slightly OUTSIDE the shaft (Z = -1.3f)
		// Rotated 90° CCW → yaw = +90° → glm::quat(vec3(0, π/2, 0))
		glm::quat doorRot = glm::quat(glm::vec3(0.0f, glm::radians(90.0f), 0.0f));

		auto& door = cave.addProp("elevator_door_left",
			createCube(0.1f, 1.8f, 0.8f), // tall and wide
			elevatorPos + glm::vec3(0.0f, 0.9f, 1.35f), // Z = -1.3 → outside
			{ 1,1,1 }, doorRot
		);
		door.textureID = tableTopTex;
	}

	// Pillars
	glm::vec3 center(-3.5f, 0.0f, 1.0f);
	float r = 8.3f;
	std::vector<glm::vec3> pillarPos = {
		center + glm::vec3(r, 0, 0),
		center + glm::vec3(0, 0, r),
		center + glm::vec3(-r, 0, 0),
		center + glm::vec3(0, 0, -r)
	};
	for (int i = 0; i < 4; ++i) {
		if (pillarPos[i].x >= 4.0f && pillarPos[i].x <= 8.0f && abs(pillarPos[i].z) < 1.0f) continue;

		Geometry pillarHigh = createCube(0.5f, 13.0f, 0.5f);
		Geometry pillarMed = createCube(0.5f, 13.0f, 0.5f); // or use fewer verts if using custom cube gen
		Geometry pillarLow = createCube(0.45f, 12.5f, 0.45f);

		auto& pillar = cave.addProp("pillar_" + std::to_string(i),
			std::move(pillarHigh),
			{ pillarPos[i].x, 1.5f, pillarPos[i].z });
		pillar.textureID = structureTex;
		pillar.lodMeshes = { std::move(pillarHigh), std::move(pillarMed), std::move(pillarLow) };
		pillar.lodDistances = { 20.0f, 40.0f };
	}

	// Center Table
	{
		glm::vec3 tableCenter = { -3.5f, -0.05f, 1.0f };
		float tableRadius = 1.2f;
		float tableHeight = 0.7f;

		// Tabletop
		auto& tabletop = cave.addProp("center_table_top",
			createCylinder(tableRadius, 0.05f, 32, 1.0f, true),
			glm::vec3(tableCenter.x, tableCenter.y + tableHeight - 0.025f, tableCenter.z) // center of top
		);
		tabletop.textureID = tableTopTex;
		int topId = cave.props.size() - 1;

		// Table legs
		float legHeight = tableHeight - 0.05f;
		for (int i = 0; i < 4; ++i) {
			float angle = glm::radians(90.0f * i);
			glm::vec3 offset = glm::vec3(
				cos(angle) * tableRadius * 0.8f,
				-legHeight * 0.5f,
				sin(angle) * tableRadius * 0.8f
			);
			auto& leg = cave.addProp("table_leg_" + std::to_string(i),
				createCylinder(0.07f, legHeight, 16, 1.0f, false),
				offset, { 1,1,1 }, {}, topId);
			leg.textureID = tableTopTex;
		}

		// Chairs 
		float chairDist = tableRadius + 0.5f;
		std::vector<float> chairAngles = { 0.0f, glm::radians(120.0f), glm::radians(-120.0f) };

		for (int i = 0; i < 3; ++i) {
			float angle = chairAngles[i];
			glm::vec3 chairWorldPos = tableCenter + glm::vec3(
				cos(angle) * chairDist,
				0.0f, // y = 0 → ground level
				sin(angle) * chairDist
			);

			// Calculate rotation to face table center
			glm::vec3 toTable = tableCenter - chairWorldPos;
			toTable.y = 0.0f;
			float yaw = atan2(toTable.z, toTable.x);

			// Seat height
			float seatHeight = 0.05f;
			float seatTopY = 0.4f;
			glm::vec3 seatPos = chairWorldPos + glm::vec3(0.0f, seatTopY - seatHeight * 0.5f, 0.0f);

			auto& seat = cave.addProp("chair_" + std::to_string(i) + "_seat",
				createCube(0.5f, seatHeight, 0.5f),
				seatPos,
				{ 1,1,1 }, glm::quat(glm::vec3(0.0f, yaw, 0.0f))
			);
			seat.textureID = tableTopTex;
			int seatId = cave.props.size() - 1;

			// Backrest
			auto& back = cave.addProp("chair_" + std::to_string(i) + "_back",
				createCube(0.5f, 0.5f, 0.05f),
				glm::vec3(0.0f, 0.5f * 0.5f + seatHeight * 0.5f, -0.25f),
				{ 1,1,1 }, {}, seatId);
			back.textureID = tableTopTex;

			// Chair legs
			float legLen = seatTopY - seatHeight;
			std::vector<glm::vec3> legOffsets = {
				glm::vec3(0.2f, -legLen * 0.5f,  0.2f),
				glm::vec3(-0.2f, -legLen * 0.5f,  0.2f),
				glm::vec3(0.2f, -legLen * 0.5f, -0.2f),
				glm::vec3(-0.2f, -legLen * 0.5f, -0.2f)
			};

			for (int li = 0; li < 4; ++li) {
				auto& leg = cave.addProp("chair_" + std::to_string(i) + "_leg_" + std::to_string(li),
					createCylinder(0.04f, legLen, 8, 1.0f, false),
					legOffsets[li],
					{ 1,1,1 }, {}, seatId);
				leg.textureID = tableTopTex;
			}
		}

		// Punching Bag
		{
			glm::vec3 bagPos = { -2.0f, 0.0f, -4.0f };

			// Base
			auto& base = cave.addProp("punching_bag_base",
				createCylinder(0.6f, 0.1f, 32, 1.0f, true),
				bagPos + glm::vec3(0.0f, 0.05f, 0.0f));
			base.textureID = tableTopTex;
			int baseId = cave.props.size() - 1;

			// Stand
			float standHeight = 1.2f;
			auto& stand = cave.addProp("punching_bag_stand",
				createCylinder(0.1f, standHeight, 16, 1.0f, false),
				glm::vec3(0.0f, 0.1f + standHeight * 0.5f, 0.0f),
				{ 1,1,1 }, {}, baseId);
			stand.textureID = structureTex;
			int standId = cave.props.size() - 1;

			// Mount
			auto& mount = cave.addProp("punching_bag_mount",
				createCube(0.3f, 0.05f, 0.3f),
				glm::vec3(0.0f, 0.1f + standHeight + 0.025f, 0.0f),
				{ 1,1,1 }, {}, standId);
			mount.textureID = tableTopTex;
			int mountId = cave.props.size() - 1;

			// Bag
			float bagHeight = 1.5f;
			float bagLocalY = -0.025f - bagHeight * 0.5f;
			auto& bag = cave.addProp("punching_bag",
				createCylinder(0.3f, bagHeight, 16, 1.0f, true),
				glm::vec3(0.0f, bagLocalY, 0.0f),
				{ 1,1,1 }, {}, mountId);
			bag.textureID = punchingBagTex;
		}

		// Rectangular Table
		{
			glm::vec3 tableCenter = glm::vec3(-9.5f, 0.0f, 1.2f);


			// Table dimensions
			float tableWidth = 2.6f;
			float tableDepth = 1.0f;
			float tableHeight = 0.75f;
			float tabletopThickness = 0.05f;

			// Tabletop 
			auto& tabletop = cave.addProp("main_table_top",
				createCube(tableWidth, tabletopThickness, tableDepth),
				tableCenter + glm::vec3(0.0f, tableHeight - tabletopThickness * 0.5f, 0.0f)
			);
			tabletop.textureID = tableTopTex;
			tabletop.rotation = glm::quat(glm::vec3(0.0f, glm::radians(90.0f), 0.0f));
			int topId = cave.props.size() - 1;

			// Legs 
			float legHeight = tableHeight - tabletopThickness;
			float legRadius = 0.06f;
			std::vector<glm::vec3> legOffsets = {
				glm::vec3(-tableWidth * 0.5f + 0.1f, -legHeight * 0.5f, -tableDepth * 0.5f + 0.1f),
				glm::vec3(tableWidth * 0.5f - 0.1f, -legHeight * 0.5f, -tableDepth * 0.5f + 0.1f),
				glm::vec3(-tableWidth * 0.5f + 0.1f, -legHeight * 0.5f,  tableDepth * 0.5f - 0.1f),
				glm::vec3(tableWidth * 0.5f - 0.1f, -legHeight * 0.5f,  tableDepth * 0.5f - 0.1f)
			};

			for (int i = 0; i < 4; ++i) {
				auto& leg = cave.addProp("table_leg_" + std::to_string(i),
					createCylinder(legRadius, legHeight, 16, 1.0f, false),
					legOffsets[i],
					{ 1,1,1 }, {}, topId);
				leg.textureID = tableTopTex;
			}

		}

		// Crates
		const int numStacks = 3;
		const float stackRadius = 5.0f;
		const float spacing = 1.0f;
		const float baseY = 0.0f;
		const float cubeHeight = 0.8f;
		const float verticalOffset = cubeHeight * 0.95f;

		struct CrateInStack {
			glm::vec3 localPos;
			float yRotDeg;
			float size;
		};

		std::vector<CrateInStack> triangle = {
			{ glm::vec3(-spacing * 0.5f, baseY + cubeHeight * 0.5f, 0.0f), -8.0f, 0.9f }, // bottom-left
			{ glm::vec3(spacing * 0.5f, baseY + cubeHeight * 0.5f, 0.0f),  6.5f, 1.0f },  // bottom-right
			{ glm::vec3(0.0f, baseY + verticalOffset + cubeHeight * 0.5f, 0.0f), 3.0f, 0.8f } // top
		};

		for (int stackIdx = 0; stackIdx < numStacks; ++stackIdx) {
			float angle = glm::radians(120.0f * stackIdx + 30.0f);
			float crateCircleRadius = 6.0f;
			glm::vec3 platformCenter = { -3.5f, 0.0f, 1.0f };

			glm::vec3 stackCenter = platformCenter + glm::vec3(
				cos(angle) * crateCircleRadius,
				0.0f,
				sin(angle) * crateCircleRadius
			);

			for (int crateIdx = 0; crateIdx < 3; ++crateIdx) {
				const auto& local = triangle[crateIdx];
				glm::vec3 worldPos = stackCenter + local.localPos;

				std::string name = "stack_" + std::to_string(stackIdx) + "_crate_" + std::to_string(crateIdx);

				// Crates are cubes, but we can still vary size slightly or just use same mesh
				// (LOD mainly useful if you replace with simpler proxy later)
				Geometry crateHigh = createCube(local.size, cubeHeight, local.size);
				Geometry crateMed = createCube(local.size, cubeHeight, local.size);
				Geometry crateLow = createCube(local.size * 0.95f, cubeHeight * 0.95f, local.size * 0.95f);

				auto& prop = cave.addProp(name, std::move(crateHigh), worldPos);
				prop.rotation = glm::vec3(0.0f, glm::radians(local.yRotDeg), 0.0f);
				prop.textureID = crateTex;
				prop.lodMeshes = { std::move(crateHigh), std::move(crateMed), std::move(crateLow) };
				prop.lodDistances = { 15.0f, 30.0f };
			}
		}

		std::cout << "Batcave built with " << cave.props.size() << " props.\n";
	}
}
