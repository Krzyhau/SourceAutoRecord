#include "OverlayRender.hpp"
#include "Modules/Console.hpp"
#include "Modules/Engine.hpp"
#include "Event.hpp"

#include <SFML/Network.hpp>
#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <cstdint>
#include <Utils/lodepng.hpp>
#include <queue>


struct ChatPopupAnimation {
	float state;
	ImageOverlayId imageId;
};

static std::vector<ChatPopupAnimation> g_active_animations;

static float easeOutElastic(float t) {
	const float c4 = (2 * 3.14159265f) / 3;
	if (t == 0) return 0;
	if (t == 1) return 1;
	return powf(2, -10 * t) * sinf((t * 10 - 0.75f) * c4) + 1;
}

ON_EVENT(FRAME) {
	float delta_time = engine->HostFrameTime(engine->engineTool->ThisPtr());

	for (auto it = g_active_animations.begin(); it != g_active_animations.end();) {
		it->state += delta_time * 0.5f;

		if (it->state >= 1.0f) {
			it = g_active_animations.erase(it);
			continue;
		}

		float scale = easeOutElastic(std::min(it->state / 1.0f, 1.0f));

		OverlayRender::setImageOverlayScale(it->imageId, {scale, scale, scale});

		++it;
	}
}

static void playPopupSound() {
	const std::string voSounds[] = {
		"npc/turret/turretlaunched01",
		"npc/turret/turretstuckintube01",
		"npc/turret/turretstuckintube02",
		"npc/turret/turretstuckintube03",
		"npc/turret/turretstuckintube04",
		"npc/turret/turretstuckintube07",
		"npc/turret/turretstuckintube08",
		"npc/turret_floor/turret_active_1",
		"npc/turret_floor/turret_autosearch_1",
		"npc/turret_floor/turret_collide_5",
		"npc/turret_floor/turret_deploy_1",
		"npc/turret_floor/turret_disabled_1",
		"npc/turret_floor/turret_pickup_1",
		"npc/turret_floor/turret_pickup_2",
		"npc/turret_floor/turret_pickup_7",
		"npc/turret_floor/turret_shotat_1",
	};
	const std::string uiSound = "ui/p2_editor_other_explo_01";

	std::string chosenVoSound = voSounds[Math::RandomNumber(0, 15)];

	std::string uiCommand = Utils::ssprintf("playvol %s 1.0", uiSound.c_str());
	engine->ExecuteCommand(uiCommand.c_str(), true);

	std::string voCommand = Utils::ssprintf("playvol %s 0.5", chosenVoSound.c_str());
	engine->ExecuteCommand(voCommand.c_str(), true);
}

static std::queue<ImageOverlayId> g_spawned_images;
const int MAX_SPAWNED_IMAGES = 10;

static float checkForFitCollision(Vector origin, Vector direction, float maxDistance) {
	CGameTrace tr;

	Vector finalDir = direction.Normalize() * maxDistance;

	Ray_t ray;
	ray.m_IsRay = true;
	ray.m_IsSwept = true;
	ray.m_Start = VectorAligned(origin.x, origin.y, origin.z);
	ray.m_Delta = VectorAligned(finalDir.x, finalDir.y, finalDir.z);
	ray.m_StartOffset = VectorAligned();
	ray.m_Extents = VectorAligned();

	CTraceFilterSimple filter;
	filter.SetPassEntity(client->GetPlayer(GET_SLOT() + 1));

	engine->TraceRayClient(engine->engineTraceClient->ThisPtr(), ray, MASK_SHOT_PORTAL, &filter, &tr);

	if (tr.fraction >= 1.0f) {
		return maxDistance;
	}

	return tr.fraction * maxDistance;
}

static void positionChatPopupImage(ImageOverlayId imageId, int width, int height) {
	const float CHAT_MSG_BASE_DIST = 128.0f;
	const float CHAT_MSG_BUMP = 10.0f;

	void *player = client->GetPlayer(GET_SLOT() + 1);
	if (player == nullptr || (int)player == -1) {
		return;
	}

	Vector cameraOrigin = client->GetAbsOrigin(player) + client->GetViewOffset(player);
	Vector cameraForward, cameraUp, cameraRight;
	QAngle cameraAngles = engine->GetAngles(GET_SLOT());
	Math::AngleVectors(cameraAngles, &cameraForward, &cameraRight, &cameraUp);

	Vector popupDirection = cameraForward 
		+ cameraRight * Math::RandomNumber(-0.5f, 0.5f) 
		+ cameraUp * Math::RandomNumber(-0.2f, 0.2f);

	float distance = checkForFitCollision(cameraOrigin, popupDirection, CHAT_MSG_BASE_DIST) - CHAT_MSG_BUMP;

	Vector popupPosition = cameraOrigin + popupDirection.Normalize() * distance;
	QAngle popupAngles = {cameraAngles.x * -0.5f, cameraAngles.y + 180.0f, 0};

	float leftDist = checkForFitCollision(popupPosition, -cameraRight, width * 0.5f);
	float rightDist = checkForFitCollision(popupPosition, cameraRight, width * 0.5f);
	float topDist = checkForFitCollision(popupPosition, cameraUp, height * 0.5f);
	float bottomDist = checkForFitCollision(popupPosition, -cameraUp, height * 0.5f);

	float horizontalShift = (rightDist - leftDist);
	float verticalShift = (topDist - bottomDist);

	popupPosition += cameraRight * horizontalShift + cameraUp * verticalShift;

	OverlayRender::setImageOverlayLocation(imageId, popupPosition, popupAngles, {1, 1, 1});
}

static void ensureImageLimit() {
	while (g_spawned_images.size() > MAX_SPAWNED_IMAGES) {
		OverlayRender::destroyImageOverlay(g_spawned_images.front());
		g_spawned_images.pop();
	}
}

static void processImageData(const std::vector<uint8_t> &imageData) {
	console->Print("Received chat popup image of size: %d bytes\n", imageData.size());

	unsigned width, height;
	std::vector<unsigned char> decoded_data;
	auto error = lodepng::decode(decoded_data, width, height, imageData.data(), imageData.size());
	if (error) {
		console->Print("Failed to decode PNG: %s\n", lodepng_error_text(error));
		return;
	}

	uint8_t* test_image_data = new uint8_t[width * height * 4];

	for (int i = 0; i < width * height; i++) {
		// RGBA to BGRA conversion
		test_image_data[i * 4 + 0] = decoded_data[i * 4 + 2];
		test_image_data[i * 4 + 1] = decoded_data[i * 4 + 1];
		test_image_data[i * 4 + 2] = decoded_data[i * 4 + 0];
		test_image_data[i * 4 + 3] = decoded_data[i * 4 + 3];
	}

	auto image_overlay = OverlayRender::createImageOverlay(width, height, test_image_data);
	delete[] test_image_data; // MemTexRegen copies the data over, we don't need it anymore

	positionChatPopupImage(image_overlay, width, height);
	g_spawned_images.push(image_overlay);
	g_active_animations.push_back({0.0f, image_overlay});
	playPopupSound();
	ensureImageLimit();
}


const unsigned short PORT = 5001;

static sf::TcpListener listener;
static sf::SocketSelector selector;

struct ChatPopupClient {
	std::unique_ptr<sf::TcpSocket> socket;
	std::vector<uint8_t> buffer;
	uint32_t expectedSize;
	bool receivingData;

	ChatPopupClient(std::unique_ptr<sf::TcpSocket> sock)
		: socket(std::move(sock))
		, expectedSize(0)
		, receivingData(false) {
	}
};

static std::vector<ChatPopupClient> chatPopupClients;

ON_INIT {
	listener.listen(PORT);
	listener.setBlocking(false);
	selector.add(listener);

	console->Print("Initialized chat popup system successfully\n");
}

static void tryHandleNewConnections() {
	if (!selector.isReady(listener)) {
		return;
	}

	auto chatPopupClient = std::make_unique<sf::TcpSocket>();
	if (listener.accept(*chatPopupClient) == sf::Socket::Status::Done) {
		chatPopupClient->setBlocking(false);
		selector.add(*chatPopupClient);
		chatPopupClients.emplace_back(std::move(chatPopupClient));

		console->Print("Chat popup system client connected\n");
	}
}

static bool tryHandleClient(ChatPopupClient &chatPopupClient) {
	if (!selector.isReady(*chatPopupClient.socket)) {
		return true;
	}

	if (!chatPopupClient.receivingData) {
		uint32_t sizeHeader;
		size_t receivedBytesCount;
		sf::Socket::Status status = chatPopupClient.socket->receive(&sizeHeader, sizeof(sizeHeader), receivedBytesCount);

		if (status == sf::Socket::Status::Disconnected || status == sf::Socket::Status::Error) {
			return false;
		}

		if (status == sf::Socket::Status::Done && receivedBytesCount == sizeof(sizeHeader)) {
			// Convert from network byte order (big-endian) to host byte order
			chatPopupClient.expectedSize = ntohl(sizeHeader);
			chatPopupClient.receivingData = true;
			chatPopupClient.buffer.clear();
			chatPopupClient.buffer.reserve(chatPopupClient.expectedSize);
		}
		return true;
	} 

	const size_t CHUNK_SIZE = 4096;
	uint8_t tempBuffer[CHUNK_SIZE];
	size_t remainingBytes = chatPopupClient.expectedSize - chatPopupClient.buffer.size();
	size_t bytesToReceive = std::min(remainingBytes, CHUNK_SIZE);
	size_t receivedBytesCount;

	sf::Socket::Status status = chatPopupClient.socket->receive(tempBuffer, bytesToReceive, receivedBytesCount);

	if (status == sf::Socket::Status::Disconnected || status == sf::Socket::Status::Error) {
		return false;
	}

	if (status == sf::Socket::Status::Done && receivedBytesCount > 0) {
		chatPopupClient.buffer.insert(chatPopupClient.buffer.end(), tempBuffer, tempBuffer + receivedBytesCount);

		if (chatPopupClient.buffer.size() >= chatPopupClient.expectedSize) {
			processImageData(chatPopupClient.buffer);

			chatPopupClient.receivingData = false;
			chatPopupClient.expectedSize = 0;
			chatPopupClient.buffer.clear();
		}
	}

	return true;
}

static void handleClients() {
	for (auto it = chatPopupClients.begin(); it != chatPopupClients.end();) {
		if (tryHandleClient(*it)) {
			it++;
			continue;
		} else {
			selector.remove(*it->socket);
			console->Print("Chat popup system client disconnected\n");
			it = chatPopupClients.erase(it);
		}
	}
}

ON_EVENT(FRAME) {
	if (!selector.wait(sf::microseconds(1))) {
		return;
	}

	tryHandleNewConnections();
	handleClients();
}
