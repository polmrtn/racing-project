#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModulePhysics.h"

#include <math.h>

ModulePhysics::ModulePhysics(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	world = NULL;
	ground = NULL;
	mouse_joint = NULL;
	debug = false;
}

// Destructor
ModulePhysics::~ModulePhysics()
{
}

bool ModulePhysics::Start()
{
	LOG("Creating Physics 2D environment");

	// Assign the member variable (do NOT declare a local "b2World* world" here, it would shadow the member)
	world = new b2World(b2Vec2(GRAVITY_X, -GRAVITY_Y));

	world->SetContactListener(this);

	// We clear the forces ourselves once per frame (see PreUpdate):
    // that way every fixed step of a frame uses the same forces, at any FPS
	world->SetAutoClearForces(false);

	// Needed to create joints like the mouse joint
	b2BodyDef bd;
	ground = world->CreateBody(&bd);

	return true;
}

update_status ModulePhysics::PreUpdate()
{
	if (paused)
	{
		world->ClearForces(); // forces of this frame are not used
		return UPDATE_CONTINUE;
	}
	accumulator += fminf(GetFrameTime(), 0.25f);

	while (accumulator >= PHYSICS_DT) {
		// Before each step: remember where every moving body is (the drawing blends from here)
		for (b2Body* b = world->GetBodyList(); b != NULL; b = b->GetNext())
		{
			PhysBody* pbody = (PhysBody*)b->GetUserData().pointer;
			if (b->GetType() == b2_dynamicBody && pbody != NULL)
				pbody->SavePrevious();
		}
		world->Step(PHYSICS_DT, 8, 3);
		accumulator -= PHYSICS_DT;
	}

	// Time left over, as a part of a step: how far to draw between the previous and the current transform
	PhysBody::blend = accumulator / PHYSICS_DT;

	// The forces of this frame were used by all its steps (0, 1 or more): clear them
	world->ClearForces();

	return UPDATE_CONTINUE;
}

update_status ModulePhysics::PostUpdate()
{
	if (IsKeyPressed(KEY_F1))
	{
		debug = !debug;
	}

	if (!debug)
	{
		// The mouse joint only lives in debug mode
		if (mouse_joint != NULL)
		{
			world->DestroyJoint(mouse_joint);
			mouse_joint = NULL;
		}
		return UPDATE_CONTINUE;
	}

	// The camera moves the world: convert the mouse from screen to world pixels first
	Vector2 mouse_world = GetScreenToWorld2D(GetMousePosition(), App->renderer->camera);
	b2Vec2 mouse_position(PIXEL_TO_METERS(mouse_world.x), PIXEL_TO_METERS(mouse_world.y));
	b2Body* body_clicked = NULL;

	// Bonus code: this will iterate all objects in the world and draw the circles
	for (b2Body* b = world->GetBodyList(); b; b = b->GetNext())
	{
		for(b2Fixture* f = b->GetFixtureList(); f; f = f->GetNext())
		{
			switch(f->GetType())
			{
				// Draw circles ------------------------------------------------
			case b2Shape::e_circle:
			{
				b2CircleShape* shape = (b2CircleShape*)f->GetShape();

				// The circle can be off the body's center (capsule ends, road circles): use its own center
				b2Vec2 pos = b->GetWorldPoint(shape->m_p);

				// Outline only: many overlapping filled circles (the road) would hide the track
				DrawCircleLines(METERS_TO_PIXELS(pos.x), METERS_TO_PIXELS(pos.y), (float)METERS_TO_PIXELS(shape->m_radius), YELLOW);

				// Radius line to see the rotation, from the circle's own center
				b2Vec2 edge = b->GetWorldPoint(shape->m_p + b2Vec2(shape->m_radius, 0.0f));
				DrawLine(METERS_TO_PIXELS(pos.x), METERS_TO_PIXELS(pos.y), METERS_TO_PIXELS(edge.x), METERS_TO_PIXELS(edge.y), WHITE);
			}
			break;

				// Draw polygons ------------------------------------------------
				case b2Shape::e_polygon:
				{
					b2PolygonShape* polygonShape = (b2PolygonShape*)f->GetShape();
					int32 count = polygonShape->m_count;
					b2Vec2 prev, v;

					for(int32 i = 0; i < count; ++i)
					{
						v = b->GetWorldPoint(polygonShape->m_vertices[i]);
						if(i > 0)
							DrawLine(METERS_TO_PIXELS(prev.x), METERS_TO_PIXELS(prev.y), METERS_TO_PIXELS(v.x), METERS_TO_PIXELS(v.y), RED);

						prev = v;
					}

					v = b->GetWorldPoint(polygonShape->m_vertices[0]);
					DrawLine(METERS_TO_PIXELS(prev.x), METERS_TO_PIXELS(prev.y), METERS_TO_PIXELS(v.x), METERS_TO_PIXELS(v.y), RED);
				}
				break;

				// Draw chains contour -------------------------------------------
				case b2Shape::e_chain:
				{
					b2ChainShape* shape = (b2ChainShape*)f->GetShape();
					b2Vec2 prev, v;

					for(int32 i = 0; i < shape->m_count; ++i)
					{
						v = b->GetWorldPoint(shape->m_vertices[i]);
						if(i > 0)
							DrawLine(METERS_TO_PIXELS(prev.x), METERS_TO_PIXELS(prev.y), METERS_TO_PIXELS(v.x), METERS_TO_PIXELS(v.y), GREEN);
						prev = v;
					}

					v = b->GetWorldPoint(shape->m_vertices[0]);
					DrawLine(METERS_TO_PIXELS(prev.x), METERS_TO_PIXELS(prev.y), METERS_TO_PIXELS(v.x), METERS_TO_PIXELS(v.y), GREEN);
				}
				break;

				// Draw a single segment(edge) ----------------------------------
				case b2Shape::e_edge:
				{
					b2EdgeShape* shape = (b2EdgeShape*)f->GetShape();
					b2Vec2 v1, v2;

					v1 = b->GetWorldPoint(shape->m_vertex1);
					v2 = b->GetWorldPoint(shape->m_vertex2);
					DrawLine(METERS_TO_PIXELS(v1.x), METERS_TO_PIXELS(v1.y), METERS_TO_PIXELS(v2.x), METERS_TO_PIXELS(v2.y), BLUE);
				}
				break;
			}

			// Mouse button 1 pressed: test if the current body contains mouse position
			// Only dynamic bodies can be dragged
			if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && mouse_joint == NULL && body_clicked == NULL
				&& b->GetType() == b2_dynamicBody && f->TestPoint(mouse_position))
			{
				body_clicked = b;
			}
		}
	}

	// A body was selected: create a mouse joint
	if (body_clicked != NULL)
	{
		b2MouseJointDef def;
		def.bodyA = ground;
		def.bodyB = body_clicked;
		def.target = mouse_position;
		def.maxForce = 100.0f * body_clicked->GetMass();
		b2LinearStiffness(def.stiffness, def.damping, 5.0f, 0.7f, def.bodyA, def.bodyB); // 5 Hz, damping ratio 0.7

		mouse_joint = (b2MouseJoint*)world->CreateJoint(&def);
		body_clicked->SetAwake(true);
	}

	// Mouse button kept down: update target position and draw a red line between both anchor points
	if (mouse_joint != NULL && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
	{
		mouse_joint->SetTarget(mouse_position);

		b2Vec2 anchor_a = mouse_joint->GetAnchorA(); // the target
		b2Vec2 anchor_b = mouse_joint->GetAnchorB(); // the point of the body we clicked
		DrawLine(METERS_TO_PIXELS(anchor_a.x), METERS_TO_PIXELS(anchor_a.y), METERS_TO_PIXELS(anchor_b.x), METERS_TO_PIXELS(anchor_b.y), RED);
	}

	// Mouse button released: destroy the joint
	if (mouse_joint != NULL && IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
	{
		world->DestroyJoint(mouse_joint);
		mouse_joint = NULL;
	}

	return UPDATE_CONTINUE;
}


// Called before quitting
bool ModulePhysics::CleanUp()
{
	LOG("Destroying physics world");

	// Delete the whole physics world! (this also frees every body, fixture and joint it owns)
	delete world;
	world = NULL;
	ground = NULL;
	mouse_joint = NULL;

	return true;
}

PhysBody* ModulePhysics::CreateCapsule(int x, int y, int half_width, int half_height)
{
	PhysBody* pbody = new PhysBody();

	b2BodyDef body;
	body.type = b2_dynamicBody;
	body.position.Set(PIXEL_TO_METERS(x), PIXEL_TO_METERS(y));
	body.userData.pointer = reinterpret_cast<uintptr_t>(pbody);
	b2Body* b = world->CreateBody(&body);

	// The circles take half_width of each end, the box fills the middle
	float radius = PIXEL_TO_METERS(half_width);
	float offset = PIXEL_TO_METERS(half_height - half_width); // center of each circle, from the middle

	b2FixtureDef fixture;
	fixture.density = 1.0f;

	// Middle box
	b2PolygonShape box;
	box.SetAsBox(radius, offset);
	fixture.shape = &box;
	b->CreateFixture(&fixture);

	// Front and back circles
	b2CircleShape circle;
	circle.m_radius = radius;

	circle.m_p.Set(0.0f, -offset);
	fixture.shape = &circle;
	b->CreateFixture(&fixture);

	circle.m_p.Set(0.0f, offset);
	b->CreateFixture(&fixture);

	pbody->body = b;
	return pbody;
}

PhysBody* ModulePhysics::CreateCircle(int x, int y, int radius, float density)
{
	PhysBody* pbody = new PhysBody();

	b2BodyDef body;
	body.type = b2_dynamicBody;
	body.position.Set(PIXEL_TO_METERS(x), PIXEL_TO_METERS(y));
	body.userData.pointer = reinterpret_cast<uintptr_t>(pbody);
	b2Body* b = world->CreateBody(&body);

	b2CircleShape shape;
	shape.m_radius = PIXEL_TO_METERS(radius);

	b2FixtureDef fixture;
	fixture.shape = &shape;
	fixture.density = density;
	b->CreateFixture(&fixture);

	pbody->body = b;
	return pbody;
}

PhysBody* ModulePhysics::CreateWall(const Vector2* points, int count, bool closed)
{
	PhysBody* pbody = new PhysBody();

	// Static body (the default type): it never moves
	b2BodyDef body;
	body.userData.pointer = reinterpret_cast<uintptr_t>(pbody);
	b2Body* b = world->CreateBody(&body);

	// One two-sided edge per pair of points
	int segments = closed ? count : count - 1;
	for (int i = 0; i < segments; ++i)
	{
		Vector2 a = points[i];
		Vector2 c = points[(i + 1) % count];

		b2EdgeShape edge;
		edge.SetTwoSided(b2Vec2(PIXEL_TO_METERS(a.x), PIXEL_TO_METERS(a.y)),
			b2Vec2(PIXEL_TO_METERS(c.x), PIXEL_TO_METERS(c.y)));

		b2FixtureDef fixture;
		fixture.shape = &edge;
		b->CreateFixture(&fixture);
	}

	pbody->body = b;
	return pbody;
}

PhysBody* ModulePhysics::CreateRoad(const Vector2* waypoints, int count, float width)
{
	PhysBody* pbody = new PhysBody();

	b2BodyDef body; // static, at (0, 0): the shapes use world coordinates directly
	body.userData.pointer = reinterpret_cast<uintptr_t>(pbody);
	b2Body* b = world->CreateBody(&body);

	float half_width = PIXEL_TO_METERS(width * 0.5f);

	for (int i = 0; i < count; ++i)
	{
		b2Vec2 a(PIXEL_TO_METERS(waypoints[i].x), PIXEL_TO_METERS(waypoints[i].y));
		b2Vec2 c(PIXEL_TO_METERS(waypoints[(i + 1) % count].x), PIXEL_TO_METERS(waypoints[(i + 1) % count].y));

		b2FixtureDef fixture;
		fixture.isSensor = true;

		// Box from this waypoint to the next one, as long as the gap and as wide as the road
		b2Vec2 delta = c - a;
		float length = delta.Length();
		if (length > PIXEL_TO_METERS(1.0f)) // two waypoints on the same spot: no box
		{
			b2PolygonShape box;
			box.SetAsBox(length * 0.5f, half_width, 0.5f * (a + c), atan2f(delta.y, delta.x));
			fixture.shape = &box;
			b->CreateFixture(&fixture);
		}

		// Circle on the waypoint: covers the outside of the corner
		b2CircleShape circle;
		circle.m_p = a;
		circle.m_radius = half_width;
		fixture.shape = &circle;
		b->CreateFixture(&fixture);
	}

	pbody->body = b;
	return pbody;
}

void ModulePhysics::DestroyBody(PhysBody* pbody)
{
	if (pbody == NULL)
		return;

	// Box2D also destroys the joints of this body: forget the mouse joint
	if (mouse_joint != NULL && mouse_joint->GetBodyB() == pbody->body)
		mouse_joint = NULL;

	world->DestroyBody(pbody->body); // Box2D frees the body and its fixtures
	delete pbody;                    // we free our own wrapper
}

// Call the listeners that are not NULL
void ModulePhysics::BeginContact(b2Contact* contact)
{
	PhysBody* a = (PhysBody*)contact->GetFixtureA()->GetBody()->GetUserData().pointer;
	PhysBody* b = (PhysBody*)contact->GetFixtureB()->GetBody()->GetUserData().pointer;

	if (a != NULL && a->listener != NULL)
		a->listener->OnCollision(a, b);

	if (b != NULL && b->listener != NULL)
		b->listener->OnCollision(b, a);
}

// Same as BeginContact, but when the two bodies stop touching
void ModulePhysics::EndContact(b2Contact* contact)
{
	PhysBody* a = (PhysBody*)contact->GetFixtureA()->GetBody()->GetUserData().pointer;
	PhysBody* b = (PhysBody*)contact->GetFixtureB()->GetBody()->GetUserData().pointer;

	if (a != NULL && a->listener != NULL)
		a->listener->OnCollisionEnd(a, b);

	if (b != NULL && b->listener != NULL)
		b->listener->OnCollisionEnd(b, a);
}

// PhysBody ------------------------------------
float PhysBody::blend = 1.0f;

void PhysBody::SavePrevious()
{
	previous_position = body->GetPosition();
	previous_angle = body->GetAngle();
	has_previous = true;
}

void PhysBody::GetPosition(float& x, float& y) const
{
	b2Vec2 pos = body->GetPosition();
	if (has_previous)
		pos = previous_position + blend * (pos - previous_position);
	x = PIXELS_PER_METER * pos.x;
	y = PIXELS_PER_METER * pos.y;
}

void PhysBody::GetPosition(int& x, int& y) const
{
	float fx, fy;
	GetPosition(fx, fy);
	x = (int)roundf(fx);
	y = (int)roundf(fy);
}

float PhysBody::GetRotation() const
{
	if (!has_previous)
		return body->GetAngle();
	return previous_angle + blend * (body->GetAngle() - previous_angle);
}


PhysBody* ModulePhysics::CreateStaticCircles(const std::vector<Vector2>& centers, const std::vector<float>& radii)
{
	PhysBody* pbody = new PhysBody();

	b2BodyDef body; // static, at (0, 0): each circle uses world coordinates directly
	body.userData.pointer = reinterpret_cast<uintptr_t>(pbody);
	b2Body* b = world->CreateBody(&body);

	for (size_t i = 0; i < centers.size(); ++i)
	{
		b2CircleShape circle;
		circle.m_p.Set(PIXEL_TO_METERS(centers[i].x), PIXEL_TO_METERS(centers[i].y));
		circle.m_radius = PIXEL_TO_METERS(radii[i]);

		b2FixtureDef fixture;
		fixture.shape = &circle;
		b->CreateFixture(&fixture);
	}

	pbody->body = b;
	return pbody;
}