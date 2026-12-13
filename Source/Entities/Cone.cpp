#include "Entities/Cone.h"
#include "ModulePhysics.h"

Cone::Cone(PhysBody* body, Texture2D texture, Vector2 home)
	: PhysicEntity(body, EntityType::CONE), texture(texture), home(home)
{
	body->body->SetLinearDamping(CONE_DAMPING);
	body->body->SetAngularDamping(CONE_DAMPING);
}

// The sprite turned like the body: a hit cone spins as it slides
void Cone::Draw() const
{
	Vector2 p = GetPosition();
	if (texture.id == 0)
	{
		DrawCircleV(p, (float)CONE_RADIUS, ORANGE);
		return;
	}

	Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
	Rectangle dest = { p.x, p.y, (float)texture.width, (float)texture.height };
	Vector2 origin = { dest.width / 2.0f, dest.height / 2.0f };
	DrawTexturePro(texture, source, dest, origin, body->GetRotation() * RAD2DEG, WHITE);
}

void Cone::ResetToHome()
{
	b2Body* b = body->body;
	b->SetTransform(b2Vec2(PIXEL_TO_METERS(home.x), PIXEL_TO_METERS(home.y)), 0.0f);
	b->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
	b->SetAngularVelocity(0.0f);
}

Vector2 Cone::GetPosition() const
{
	int x, y;
	body->GetPosition(x, y);
	return { (float)x, (float)y };
}

Vector2 Cone::GetTipPosition() const
{
	// "Up" in the sprite (0, -offset), turned by the body's angle
	float angle = body->GetRotation();
	Vector2 p = GetPosition();
	return { p.x + sinf(angle) * CONE_TIP_OFFSET, p.y - cosf(angle) * CONE_TIP_OFFSET };
}