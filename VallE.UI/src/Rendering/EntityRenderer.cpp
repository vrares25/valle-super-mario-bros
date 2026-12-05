#include "Rendering/EntityRenderer.h"

#include "Sprites/PlayerFrames.h"

namespace
{
	const sf::Color QuestionBlockColor(248, 184, 0);
	const sf::Color UsedBlockColor(136, 76, 36);
	const sf::Color BlockDetailColor(120, 60, 0);
	const sf::Color GoombaColor(150, 80, 30);
	const sf::Color GoombaFeetColor(60, 30, 10);
	const sf::Color CoinColor(252, 216, 60);
	const sf::Color MushroomCapColor(200, 30, 30);
	const sf::Color MushroomStemColor(250, 220, 170);
	const sf::Color KoopaShellColor(0, 168, 0);
	const sf::Color KoopaShellRimColor(240, 240, 200);
	const sf::Color KoopaHeadColor(252, 216, 168);
	const sf::Color FlowerPetalColor(248, 120, 32);
	const sf::Color FlowerCenterColor(252, 236, 120);
	const sf::Color FlowerStemColor(0, 168, 0);
	const sf::Color FireballColor(252, 140, 20);
	const sf::Color UnknownEntityColor(255, 0, 255);

	sf::RectangleShape MakeBox(sf::Vector2f position, sf::Vector2f size, sf::Color color)
	{
		sf::RectangleShape box(size);
		box.setPosition(position);
		box.setFillColor(color);
		return box;
	}

	void DrawQuestionBlock(sf::RenderTarget& target, const valle::IEntity& block, sf::Vector2f position,
	                       sf::Vector2f size)
	{
		const bool isUsed = block.GetState() == valle::EEntityState::Used;
		target.draw(MakeBox(position, size, isUsed ? UsedBlockColor : QuestionBlockColor));
		if (!isUsed)
		{
			const sf::Vector2f markSize = size * 0.3f;
			target.draw(MakeBox(position + (size - markSize) / 2.f, markSize, BlockDetailColor));
		}
	}

	void DrawGoomba(sf::RenderTarget& target, const valle::IEntity& goomba, sf::Vector2f position, sf::Vector2f size)
	{
		if (goomba.GetState() == valle::EEntityState::Stomped)
		{
			const float flatHeight = size.y * 0.35f;
			target.draw(MakeBox({position.x, position.y + size.y - flatHeight}, {size.x, flatHeight}, GoombaColor));
			return;
		}
		target.draw(MakeBox(position, {size.x, size.y * 0.8f}, GoombaColor));
		target.draw(MakeBox({position.x, position.y + size.y * 0.8f}, {size.x, size.y * 0.2f}, GoombaFeetColor));
	}

	void DrawKoopa(sf::RenderTarget& target, const valle::IEntity& koopa, sf::Vector2f position, sf::Vector2f size)
	{
		const valle::EEntityState state = koopa.GetState();
		if (state == valle::EEntityState::InShell || state == valle::EEntityState::ShellSliding)
		{
			target.draw(MakeBox(position, size, KoopaShellColor));
			target.draw(
			    MakeBox({position.x, position.y + size.y * 0.7f}, {size.x, size.y * 0.12f}, KoopaShellRimColor));
			return;
		}
		// Walking: the shell below, the head on the side it faces.
		const float shellTop = position.y + size.y * 0.35f;
		target.draw(MakeBox({position.x, shellTop}, {size.x, position.y + size.y - shellTop}, KoopaShellColor));
		const sf::Vector2f headSize(size.x * 0.5f, size.y * 0.4f);
		const float headX =
		    koopa.GetFacing() == valle::EDirection::Right ? position.x + size.x - headSize.x : position.x;
		target.draw(MakeBox({headX, position.y}, headSize, KoopaHeadColor));
	}

	// The shape shared by the power-ups: a stem in the bottom half, under a cap that covers the top half.
	void DrawStemAndCap(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size, float stemWidthShare,
	                    sf::Color stemColor, sf::Color capColor)
	{
		const sf::Vector2f stemSize(size.x * stemWidthShare, size.y * 0.5f);
		target.draw(
		    MakeBox({position.x + (size.x - stemSize.x) / 2.f, position.y + size.y - stemSize.y}, stemSize, stemColor));
		target.draw(MakeBox(position, {size.x, size.y * 0.55f}, capColor));
	}

	void DrawFireFlower(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size)
	{
		DrawStemAndCap(target, position, size, 0.2f, FlowerStemColor, FlowerPetalColor);
		const sf::Vector2f centerSize(size.x * 0.4f, size.y * 0.25f);
		target.draw(MakeBox({position.x + (size.x - centerSize.x) / 2.f, position.y + size.y * 0.15f}, centerSize,
		                    FlowerCenterColor));
	}

	void DrawFireball(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size)
	{
		sf::CircleShape ball(size.x / 2.f);
		ball.setPosition(position);
		ball.setFillColor(FireballColor);
		target.draw(ball);
	}

	void DrawMushroom(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size)
	{
		DrawStemAndCap(target, position, size, 0.5f, MushroomStemColor, MushroomCapColor);
	}

	void DrawTileArt(sf::RenderTarget& target, const TileAtlas& tileAtlas, ETileArt art, sf::Vector2f position)
	{
		sf::Sprite sprite(tileAtlas.GetTexture(), tileAtlas.GetTextureRect(art));
		const float scale = 1.f / static_cast<float>(tileAtlas.GetTileSize());
		sprite.setScale({scale, scale});
		sprite.setPosition(position);
		target.draw(sprite);
	}
} // namespace

EntityRenderer::EntityRenderer(std::size_t characterIndex) : m_characterIndex(characterIndex)
{
}

void EntityRenderer::Draw(sf::RenderTarget& target, const valle::IEntity& entity, const TileAtlas& tileAtlas) const
{
	const sf::Vector2f position(entity.GetX(), entity.GetY());
	const sf::Vector2f size(entity.GetWidth(), entity.GetHeight());

	switch (entity.GetType())
	{
	case valle::EEntityType::Player:
		// Drawn by DrawPlayer: the sprite needs the form and the pose, which IEntity does not tell.
		break;
	case valle::EEntityType::BrickBlock:
		DrawTileArt(target, tileAtlas, ETileArt::Brick, position);
		break;
	case valle::EEntityType::QuestionBlock:
		DrawQuestionBlock(target, entity, position, size);
		break;
	case valle::EEntityType::Goomba:
		DrawGoomba(target, entity, position, size);
		break;
	case valle::EEntityType::Coin:
		target.draw(MakeBox(position, size, CoinColor));
		break;
	case valle::EEntityType::Mushroom:
		DrawMushroom(target, position, size);
		break;
	case valle::EEntityType::Koopa:
		DrawKoopa(target, entity, position, size);
		break;
	case valle::EEntityType::FireFlower:
		DrawFireFlower(target, position, size);
		break;
	case valle::EEntityType::Fireball:
		DrawFireball(target, position, size);
		break;
	default:
		target.draw(MakeBox(position, size, UnknownEntityColor));
		break;
	}
}

void EntityRenderer::DrawPlayer(sf::RenderTarget& target, const valle::IPlayer& player, const PlayerPose& pose) const
{
	const valle::IEntity& entity = player.AsEntity();
	sf::Sprite sprite = m_spriteAtlas.MakePlayerSprite(m_characterIndex, pose.form, pose.frame);
	// Feet on the bottom-centre of the hitbox, which is narrower and a little shorter than the frame.
	sprite.setPosition({entity.GetX() + entity.GetWidth() / 2.f, entity.GetY() + entity.GetHeight()});
	// One tile is PixelsPerTile art pixels; a negative X scale mirrors the right-facing frame.
	const float scale = 1.f / static_cast<float>(PlayerFrames::PixelsPerTile);
	const float facing = entity.GetFacing() == valle::EDirection::Left ? -1.f : 1.f;
	sprite.setScale({facing * scale, scale});
	target.draw(sprite);
}
