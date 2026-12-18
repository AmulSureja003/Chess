#include "game/Game.hpp"
#include "gui/AppSession.hpp"
#include "gui/Application.hpp"
#include "gui/Button.hpp"
#include "gui/GameplayHud.hpp"
#include "gui/MainMenu.hpp"
#include "gui/ModalDialog.hpp"
#include "gui/PlayerNameDialog.hpp"
#include "gui/Renderer.hpp"
#include "input/BoardController.hpp"
#include "input/InputHandler.hpp"
#include "pieces/Piece.hpp"
#include "resources/ResourceManager.hpp"
#include "storage/FileStorage.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RenderTexture.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

namespace
{

struct ScopedGuiStorage
{
    std::filesystem::path root;

    explicit ScopedGuiStorage(const std::string& tag)
    {
        std::error_code ec;
        root = std::filesystem::temp_directory_path(ec) / ("ChessGuiTest_" + tag);
        std::filesystem::remove_all(root, ec);
    }

    ~ScopedGuiStorage()
    {
        std::error_code ec;
        std::filesystem::remove_all(root, ec);
    }
};

int g_failures = 0;

void check(bool condition, const char* expr, int line)
{
    if (!condition)
    {
        std::cerr << "GUI test failed at line " << line << ": " << expr << '\n';
        ++g_failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

bool squareCenterMatchesColor(const sf::Image& img,
                              const chess::gui::Renderer& renderer,
                              int row,
                              int col,
                              const sf::Color& expected)
{
    const sf::FloatRect rect = renderer.getSquareRect(row, col);
    const sf::Vector2f center = rect.getCenter();
    const sf::Color actual = img.getPixel(
        {static_cast<unsigned int>(center.x), static_cast<unsigned int>(center.y)}
    );
    return actual == expected;
}

bool squareHasRenderedPiece(const sf::Image& img,
                            const chess::gui::Renderer& renderer,
                            int row,
                            int col,
                            const sf::Color& squareBg)
{
    const sf::FloatRect rect = renderer.getSquareRect(row, col);
    const unsigned int x0 = static_cast<unsigned int>(rect.position.x + rect.size.x * 0.25f);
    const unsigned int x1 = static_cast<unsigned int>(rect.position.x + rect.size.x * 0.75f);
    const unsigned int y0 = static_cast<unsigned int>(rect.position.y + rect.size.y * 0.25f);
    const unsigned int y1 = static_cast<unsigned int>(rect.position.y + rect.size.y * 0.75f);

    for (unsigned int y = y0; y <= y1; y += 2)
    {
        for (unsigned int x = x0; x <= x1; x += 2)
        {
            if (img.getPixel({x, y}) != squareBg)
            {
                return true;
            }
        }
    }
    return false;
}

void clickSquare(chess::input::BoardController& controller,
                 chess::Game& game,
                 const chess::gui::Renderer& renderer,
                 const chess::Position& sq)
{
    const sf::Vector2f pt = renderer.boardToPixelCenter(sq);
    controller.handleLeftPress(pt, game, renderer);
    controller.handleLeftRelease(pt, game, renderer);
}

void dragSquare(chess::input::BoardController& controller,
                chess::Game& game,
                const chess::gui::Renderer& renderer,
                const chess::Position& from,
                sf::Vector2f dropPoint)
{
    const sf::Vector2f startPt = renderer.boardToPixelCenter(from);
    controller.handleLeftPress(startPt, game, renderer);
    controller.handleMouseMove({startPt.x + 12.f, startPt.y + 12.f}, game);
    controller.handleMouseMove(dropPoint, game);
    controller.handleLeftRelease(dropPoint, game, renderer);
}

void testCoordinateMappingAndResizing(chess::gui::Renderer& renderer)
{
    for (const sf::Vector2u size : {sf::Vector2u{1024u, 720u},
                                    sf::Vector2u{800u, 900u},
                                    sf::Vector2u{1440u, 860u}})
    {
        renderer.updateLayout(size);
        for (int r = 0; r < chess::BOARD_SIZE; ++r)
        {
            for (int c = 0; c < chess::BOARD_SIZE; ++c)
            {
                const sf::Vector2f center = renderer.boardToPixelCenter({r, c});
                const auto mapped = renderer.pixelToBoard(center);
                CHECK(mapped.has_value() && *mapped == (chess::Position{r, c}));
            }
        }

        CHECK(!renderer.pixelToBoard({2.f, 2.f}).has_value());
        CHECK(!renderer.pixelToBoard({static_cast<float>(size.x) - 2.f, 50.f}).has_value());
    }

    renderer.updateLayout({1024u, 720u});
}

void testInputHandlerEvents()
{
    chess::input::InputHandler input;
    input.beginFrame();

    input.handleEvent(sf::Event::MouseButtonPressed{sf::Mouse::Button::Left, {100, 200}});
    input.handleEvent(sf::Event::MouseMoved{{130, 210}});
    input.handleEvent(sf::Event::MouseButtonReleased{sf::Mouse::Button::Left, {130, 210}});
    input.handleEvent(sf::Event::MouseButtonPressed{sf::Mouse::Button::Right, {140, 220}});
    input.handleEvent(sf::Event::KeyPressed{
        sf::Keyboard::Key::Escape, sf::Keyboard::Scancode::Escape, false, false, false, false
    });
    input.handleEvent(sf::Event::Resized{{1280u, 800u}});
    input.handleEvent(sf::Event::Closed{});

    const auto& events = input.getEvents();
    CHECK(events.size() == 5);
    CHECK(events[0].type == chess::input::InputEventType::LeftPressed);
    CHECK(events[1].type == chess::input::InputEventType::MouseMoved);
    CHECK(events[2].type == chess::input::InputEventType::LeftReleased);
    CHECK(events[3].type == chess::input::InputEventType::RightPressed);
    CHECK(events[4].type == chess::input::InputEventType::EscapePressed);

    const auto resize = input.consumeResize();
    CHECK(resize.has_value() && resize->x == 1280u && resize->y == 800u);
    CHECK(!input.consumeResize().has_value());
    CHECK(input.isCloseRequested());
}

void testMouseAndKeyboardInteractions(const chess::resources::ResourceManager& resources)
{
    chess::gui::Renderer renderer;
    renderer.updateLayout({1024u, 720u});

    chess::Game game(chess::GameMode::Multiplayer);
    chess::input::BoardController controller;

    // 1. Left-click select, switch friendly piece, right-click cancel, Escape cancel
    clickSquare(controller, game, renderer, {6, 4}); // e2
    CHECK(controller.getVisualState().selectedSquare == (chess::Position{6, 4}));
    CHECK(controller.getSelectedLegalDestinations().size() == 2);

    clickSquare(controller, game, renderer, {6, 3}); // switch to d2
    CHECK(controller.getVisualState().selectedSquare == (chess::Position{6, 3}));
    CHECK(game.getCurrentTurn() == chess::PieceColor::White);

    controller.handleRightClick();
    CHECK(!controller.getVisualState().selectedSquare.has_value());

    clickSquare(controller, game, renderer, {6, 4}); // re-select e2
    CHECK(controller.getVisualState().selectedSquare == (chess::Position{6, 4}));
    controller.handleEscape();
    CHECK(!controller.getVisualState().selectedSquare.has_value());

    // 2. Click-to-move (and verify subsequent release doesn't double-commit)
    clickSquare(controller, game, renderer, {6, 4}); // select e2
    clickSquare(controller, game, renderer, {4, 4}); // move e2->e4
    CHECK(game.getBoard().isEmpty({6, 4}));
    CHECK(game.getBoard().getPiece({4, 4}) != nullptr);
    CHECK(game.getCurrentTurn() == chess::PieceColor::Black);
    CHECK(!controller.getVisualState().selectedSquare.has_value());

    // 3. Drag-and-drop move (Black d7->d5) & invalid drop snap-back
    dragSquare(controller, game, renderer, {1, 3}, renderer.boardToPixelCenter({3, 3}));
    CHECK(game.getBoard().isEmpty({1, 3}));
    CHECK(game.getBoard().getPiece({3, 3}) != nullptr);
    CHECK(game.getCurrentTurn() == chess::PieceColor::White);

    // Invalid off-board drop & illegal square drop return piece to origin
    dragSquare(controller, game, renderer, {4, 4}, {5.f, 5.f});
    CHECK(game.getBoard().getPiece({4, 4}) != nullptr);
    CHECK(game.getCurrentTurn() == chess::PieceColor::White);
    CHECK(!controller.getVisualState().isDragging);

    // Drop back onto origin keeps piece on origin and selected
    dragSquare(controller, game, renderer, {4, 4}, renderer.boardToPixelCenter({4, 4}));
    CHECK(game.getBoard().getPiece({4, 4}) != nullptr);
    CHECK(controller.getVisualState().selectedSquare == (chess::Position{4, 4}));
    CHECK(!controller.getVisualState().isDragging);

    // Click-to-capture opponent pawn (e4xd5)
    clickSquare(controller, game, renderer, {3, 3});
    CHECK(game.getPlayer1().getScore() == 1);
    CHECK(game.getCurrentTurn() == chess::PieceColor::Black);

    // 4. Visual drag rendering test (origin square clear, dragged piece drawn at cursor)
    const sf::Vector2f bKnightPt = renderer.boardToPixelCenter({0, 1});
    const sf::Vector2f hoverPt = renderer.boardToPixelCenter({4, 4});
    controller.handleLeftPress(bKnightPt, game, renderer);
    controller.handleMouseMove({bKnightPt.x + 15.f, bKnightPt.y + 15.f}, game);
    controller.handleMouseMove(hoverPt, game);
    CHECK(controller.getVisualState().isDragging);
    CHECK(controller.getVisualState().draggingFrom == (chess::Position{0, 1}));

    sf::RenderTexture dragRt({1024u, 720u});
    renderer.clear(dragRt);
    renderer.render(dragRt, resources, game, controller.getVisualState());
    dragRt.display();
    const sf::Image dragImg = dragRt.getTexture().copyToImage();
    const sf::FloatRect originRect = renderer.getSquareRect(0, 1);
    const sf::Color tintedOriginBg = dragImg.getPixel({
        static_cast<unsigned int>(originRect.position.x + 6.f),
        static_cast<unsigned int>(originRect.position.y + 6.f)
    });
    CHECK(tintedOriginBg != sf::Color(112, 112, 112));
    CHECK(squareCenterMatchesColor(dragImg, renderer, 0, 1, tintedOriginBg));
    CHECK(squareHasRenderedPiece(dragImg, renderer, 4, 4, sf::Color(216, 216, 216)));

    // Right-click cancels active drag and restores piece visually
    controller.handleRightClick();
    CHECK(!controller.getVisualState().isDragging);
    CHECK(game.getBoard().getPiece({0, 1}) != nullptr);

    // 5. Accurate input after window resize
    renderer.updateLayout({1360u, 820u});
    clickSquare(controller, game, renderer, {1, 0}); // Black a7
    clickSquare(controller, game, renderer, {3, 0}); // Black a5
    CHECK(game.getBoard().getPiece({3, 0}) != nullptr);
    CHECK(game.getCurrentTurn() == chess::PieceColor::White);

    // 6. Block interaction when modal dialog open, promotion pending, and game over
    controller.setModalDialogOpen(true);
    CHECK(controller.isBoardBlocked(game));
    clickSquare(controller, game, renderer, {6, 0});
    CHECK(!controller.getVisualState().selectedSquare.has_value());
    controller.handleEscape(); // Escape closes modal dialog
    CHECK(!controller.isModalDialogOpen());

    // Reach promotion via legal moves from a fresh game: 1. b4 a5 2. bxa5 Nc6 3. a6 Nb4 4. axb7 Nd5 5. bxa8
    game.reset();
    renderer.updateLayout({1024u, 720u});
    const std::pair<chess::Position, chess::Position> promoSeq[] = {
        {{6, 1}, {4, 1}}, {{1, 0}, {3, 0}},
        {{4, 1}, {3, 0}}, {{0, 1}, {2, 2}},
        {{3, 0}, {2, 0}}, {{2, 2}, {4, 1}},
        {{2, 0}, {1, 1}}, {{4, 1}, {3, 3}},
        {{1, 1}, {0, 0}}
    };
    for (const auto& [from, to] : promoSeq)
    {
        clickSquare(controller, game, renderer, from);
        clickSquare(controller, game, renderer, to);
    }
    CHECK(game.hasPendingPromotion());
    CHECK(controller.isBoardBlocked(game));
    clickSquare(controller, game, renderer, {6, 4});
    CHECK(!controller.getVisualState().selectedSquare.has_value());
    CHECK(game.completePromotion(chess::PieceType::Queen));
    CHECK(!controller.isBoardBlocked(game));

    // Game over blocks interaction (Fool's Mate)
    game.reset();
    clickSquare(controller, game, renderer, {6, 5});
    clickSquare(controller, game, renderer, {5, 5});
    clickSquare(controller, game, renderer, {1, 4});
    clickSquare(controller, game, renderer, {3, 4});
    clickSquare(controller, game, renderer, {6, 6});
    clickSquare(controller, game, renderer, {4, 6});
    clickSquare(controller, game, renderer, {0, 3});
    clickSquare(controller, game, renderer, {4, 7});
    CHECK(game.isGameOver());
    CHECK(controller.isBoardBlocked(game));
    clickSquare(controller, game, renderer, {6, 4});
    CHECK(!controller.getVisualState().selectedSquare.has_value());
}

void testButtonAndMainMenu(const chess::resources::ResourceManager& resources)
{
    const sf::Font* font = resources.getFont("ui_bold");
    CHECK(font != nullptr);

    // 1. Button hover, pressed, release-off-button cancel, and disabled states
    chess::gui::Button btn({{100.f, 100.f}, {200.f, 50.f}}, "Test");
    CHECK(btn.getVisualState() == chess::gui::ButtonState::Normal);

    btn.handleMouseMove({150.f, 125.f});
    CHECK(btn.getVisualState() == chess::gui::ButtonState::Hovered);

    btn.handleLeftPress({150.f, 125.f});
    CHECK(btn.getVisualState() == chess::gui::ButtonState::Pressed);
    CHECK(!btn.handleLeftRelease({10.f, 10.f})); // Dragged off button -> canceled

    btn.handleLeftPress({150.f, 125.f});
    CHECK(btn.handleLeftRelease({160.f, 130.f})); // Released inside -> clicked

    btn.setEnabled(false);
    CHECK(btn.getVisualState() == chess::gui::ButtonState::Disabled);
    btn.handleMouseMove({150.f, 125.f});
    btn.handleLeftPress({150.f, 125.f});
    CHECK(!btn.handleLeftRelease({150.f, 125.f}));
    CHECK(btn.getVisualState() == chess::gui::ButtonState::Disabled);

    // 2. MainMenu navigation: Root (Play Game, Exit) -> DifficultySelect (Easy, Medium, Expert)
    chess::gui::MainMenu menu;
    menu.updateLayout({1024u, 720u});
    CHECK(menu.getCurrentView() == chess::gui::MenuView::Root);

    auto clickBtn = [](chess::gui::MainMenu& m, const chess::gui::Button& b) -> chess::gui::MenuAction
    {
        const sf::Vector2f center = b.getBounds().getCenter();
        m.handleMouseMove(center);
        m.handleLeftPress(center);
        return m.handleLeftRelease(center);
    };

    // Click Play Game -> ModeSelect (Single Player / Multiplayer / Back) -> DifficultySelect
    CHECK(clickBtn(menu, menu.getPlayButton()) == chess::gui::MenuAction::None);
    CHECK(menu.getCurrentView() == chess::gui::MenuView::ModeSelect);

    // Escape from ModeSelect returns to Root; clicking Exit returns MenuAction::Exit
    menu.handleEscape();
    CHECK(menu.getCurrentView() == chess::gui::MenuView::Root);
    CHECK(clickBtn(menu, menu.getExitButton()) == chess::gui::MenuAction::Exit);

    // Test ModeSelect -> SinglePlayer -> Easy/Medium/Expert -> Back -> Multiplayer (direct start)
    CHECK(clickBtn(menu, menu.getPlayButton()) == chess::gui::MenuAction::None);
    CHECK(clickBtn(menu, menu.getSinglePlayerButton()) == chess::gui::MenuAction::None);
    CHECK(menu.getCurrentView() == chess::gui::MenuView::DifficultySelect);
    CHECK(clickBtn(menu, menu.getEasyButton()) == chess::gui::MenuAction::StartEasy);
    CHECK(clickBtn(menu, menu.getMediumButton()) == chess::gui::MenuAction::StartMedium);
    CHECK(clickBtn(menu, menu.getExpertButton()) == chess::gui::MenuAction::StartExpert);
    CHECK(clickBtn(menu, menu.getDifficultyBackButton()) == chess::gui::MenuAction::None);
    CHECK(menu.getCurrentView() == chess::gui::MenuView::ModeSelect);
    CHECK(clickBtn(menu, menu.getMultiplayerButton()) == chess::gui::MenuAction::StartMultiplayer);

    // Offscreen render check for both Root and DifficultySelect
    sf::RenderTexture rt({1024u, 720u});
    rt.clear(sf::Color(34, 34, 34));
    menu.render(rt, font);
    rt.display();
    menu.resetToRoot();
    rt.clear(sf::Color(34, 34, 34));
    menu.render(rt, font);
    rt.display();
}

void testDifficultyHighlightModes(const chess::resources::ResourceManager& resources)
{
    chess::gui::Renderer renderer;
    renderer.updateLayout({1024u, 720u});

    const sf::Color lightSq(216, 216, 216);
    const sf::Color darkSq(112, 112, 112);

    auto setupCaptureScenario = [](chess::GameMode mode, std::optional<chess::Difficulty> diff)
    {
        chess::Game g(mode, diff);
        CHECK(g.makeMove({6, 4}, {4, 4})); // 1. e4
        CHECK(g.makeMove({1, 3}, {3, 3})); // 1... d5
        return g; // White e4 pawn can move to e5 (4->3) OR capture d5 (3,3)
    };

    // MULTIPLAYER and SINGLE PLAYER (Easy & Medium): selected piece + legal destinations + legal captures highlighted
    for (const auto& cfg : {std::pair{chess::GameMode::Multiplayer, std::optional<chess::Difficulty>{}},
                            std::pair{chess::GameMode::SinglePlayer, std::optional<chess::Difficulty>{chess::Difficulty::Easy}},
                            std::pair{chess::GameMode::SinglePlayer, std::optional<chess::Difficulty>{chess::Difficulty::Medium}}})
    {
        chess::Game game = setupCaptureScenario(cfg.first, cfg.second);
        chess::input::BoardController controller;

        clickSquare(controller, game, renderer, {4, 4}); // Select e4 pawn
        const auto& vs = controller.getVisualState();
        CHECK(vs.selectedSquare == (chess::Position{4, 4}));
        CHECK(vs.legalMoveHighlights.size() == 1);
        CHECK(vs.legalMoveHighlights[0] == (chess::Position{3, 4})); // e5
        CHECK(vs.legalCaptureHighlights.size() == 1);
        CHECK(vs.legalCaptureHighlights[0] == (chess::Position{3, 3})); // d5 capture

        sf::RenderTexture rt({1024u, 720u});
        renderer.clear(rt);
        renderer.render(rt, resources, game, vs);
        rt.display();
        const sf::Image img = rt.getTexture().copyToImage();

        // Destination e5 (3,4) [dark] has a dot rendered at its center
        CHECK(!squareCenterMatchesColor(img, renderer, 3, 4, darkSq));
        // Capture square d5 (3,3) [light] has a capture ring near its outer edge
        const sf::FloatRect d5Rect = renderer.getSquareRect(3, 3);
        const sf::Color ringPixel = img.getPixel({
            static_cast<unsigned int>(d5Rect.getCenter().x),
            static_cast<unsigned int>(d5Rect.position.y + d5Rect.size.y * 0.09f)
        });
        CHECK(ringPixel != lightSq);
    }

    // SINGLE PLAYER EXPERT: selected piece highlighted, NO legal move dots or capture rings, same rules enforced
    {
        chess::Game game = setupCaptureScenario(chess::GameMode::SinglePlayer, chess::Difficulty::Expert);
        chess::input::BoardController controller;

        clickSquare(controller, game, renderer, {4, 4}); // Select e4 pawn
        const auto& vs = controller.getVisualState();
        CHECK(vs.selectedSquare == (chess::Position{4, 4}));
        CHECK(vs.legalMoveHighlights.empty());
        CHECK(vs.legalCaptureHighlights.empty());

        sf::RenderTexture rt({1024u, 720u});
        renderer.clear(rt);
        renderer.render(rt, resources, game, vs);
        rt.display();
        const sf::Image img = rt.getTexture().copyToImage();

        // e5 (3,4) remains pure dark square color (no dot)
        CHECK(squareCenterMatchesColor(img, renderer, 3, 4, darkSq));
        // d5 (3,3) outer ring area remains pure light square color (no ring)
        const sf::FloatRect d5Rect = renderer.getSquareRect(3, 3);
        const sf::Color edgePixel = img.getPixel({
            static_cast<unsigned int>(d5Rect.getCenter().x),
            static_cast<unsigned int>(d5Rect.position.y + d5Rect.size.y * 0.09f)
        });
        CHECK(edgePixel == lightSq);

        // Identical chess rules still enforced: White can capture d5 in Expert mode
        clickSquare(controller, game, renderer, {3, 3});
        CHECK(game.getPlayer1().getScore() == 1);
        CHECK(game.getCurrentTurn() == chess::PieceColor::Black);
    }
}

bool rectInside(const sf::FloatRect& outer, const sf::FloatRect& inner)
{
    return inner.position.x >= outer.position.x - 0.5f &&
           inner.position.y >= outer.position.y - 0.5f &&
           (inner.position.x + inner.size.x) <= (outer.position.x + outer.size.x + 0.5f) &&
           (inner.position.y + inner.size.y) <= (outer.position.y + outer.size.y + 0.5f);
}

void testGameplayHudAndLayout(const chess::resources::ResourceManager& resources)
{
    chess::gui::Renderer renderer;
    chess::gui::GameplayHud hud;

    // 1. Verify zero overlap between board and HUD panels/buttons across landscape & portrait
    for (const sf::Vector2u size : {sf::Vector2u{1024u, 720u}, sf::Vector2u{720u, 900u}})
    {
        renderer.updateLayout(size);
        hud.updateLayout(renderer.getSidebarArea());

        const sf::FloatRect board = renderer.getBoardArea();
        const sf::FloatRect sidebar = renderer.getSidebarArea();
        CHECK(!board.findIntersection(sidebar).has_value());

        CHECK(rectInside(sidebar, hud.getStatusCardBounds()));
        CHECK(rectInside(sidebar, hud.getPlayer1CardBounds()));
        CHECK(rectInside(sidebar, hud.getPlayer2CardBounds()));
        CHECK(rectInside(sidebar, hud.getClaimDrawButton().getBounds()));
        CHECK(rectInside(sidebar, hud.getSaveButton().getBounds()));
        CHECK(rectInside(sidebar, hud.getRestartButton().getBounds()));
        CHECK(rectInside(sidebar, hud.getMainMenuButton().getBounds()));

        CHECK(!hud.getPlayer1CardBounds().findIntersection(hud.getPlayer2CardBounds()).has_value());
        CHECK(!hud.getSaveButton().getBounds().findIntersection(hud.getRestartButton().getBounds()).has_value());
        CHECK(!hud.getRestartButton().getBounds().findIntersection(hud.getMainMenuButton().getBounds()).has_value());
    }

    // 2. Verify active-turn highlight border swaps, captured-piece rendering, and buttons
    renderer.updateLayout({1024u, 720u});
    hud.updateLayout(renderer.getSidebarArea());

    chess::Game game(chess::Difficulty::Easy, chess::GameMode::SinglePlayer);
    hud.syncWithGame(game);
    CHECK(!hud.isClaimDrawVisible());
    CHECK(game.getDifficulty().has_value());
    CHECK(chess::gui::GameplayHud::difficultyLabel(*game.getDifficulty()) == "Easy");
    CHECK(chess::gui::GameplayHud::statusLabel(game) == "Status: In Progress");

    sf::RenderTexture rt({1024u, 720u});
    auto renderFullScreen = [&]()
    {
        renderer.clear(rt);
        renderer.render(rt, resources, game);
        hud.render(rt, resources, game);
        rt.display();
        return rt.getTexture().copyToImage();
    };

    const sf::Image imgTurn1 = renderFullScreen();
    const sf::FloatRect p1Bounds = hud.getPlayer1CardBounds();
    const sf::FloatRect p2Bounds = hud.getPlayer2CardBounds();
    const sf::Color p1BorderOnWhite = imgTurn1.getPixel({
        static_cast<unsigned int>(p1Bounds.position.x + p1Bounds.size.x * 0.5f),
        static_cast<unsigned int>(p1Bounds.position.y - 1.f)
    });
    const sf::Color p2BorderOnWhite = imgTurn1.getPixel({
        static_cast<unsigned int>(p2Bounds.position.x + p2Bounds.size.x * 0.5f),
        static_cast<unsigned int>(p2Bounds.position.y - 1.f)
    });
    CHECK(p1BorderOnWhite == sf::Color(226, 226, 226));
    CHECK(p2BorderOnWhite == sf::Color(86, 86, 86));

    // Play 1. e4 -> Black active border highlights Player 2
    CHECK(game.makeMove({6, 4}, {4, 4}));
    hud.syncWithGame(game);
    const sf::Image imgTurn2 = renderFullScreen();
    const sf::Color p1BorderOnBlack = imgTurn2.getPixel({
        static_cast<unsigned int>(p1Bounds.position.x + p1Bounds.size.x * 0.5f),
        static_cast<unsigned int>(p1Bounds.position.y - 1.f)
    });
    const sf::Color p2BorderOnBlack = imgTurn2.getPixel({
        static_cast<unsigned int>(p2Bounds.position.x + p2Bounds.size.x * 0.5f),
        static_cast<unsigned int>(p2Bounds.position.y - 1.f)
    });
    CHECK(p1BorderOnBlack == sf::Color(86, 86, 86));
    CHECK(p2BorderOnBlack == sf::Color(226, 226, 226));

    // 3. Test Claim Draw button visibility and action on threefold repetition
    game.reset();
    for (int i = 0; i < 2; ++i)
    {
        CHECK(game.makeMove({7, 6}, {5, 5}));
        CHECK(game.makeMove({0, 6}, {2, 5}));
        CHECK(game.makeMove({5, 5}, {7, 6}));
        CHECK(game.makeMove({2, 5}, {0, 6}));
    }
    hud.syncWithGame(game);
    CHECK(hud.isClaimDrawVisible());
    CHECK(hud.getClaimDrawButton().isEnabled());

    auto clickHudBtn = [&hud](const chess::gui::Button& btn)
    {
        const sf::Vector2f c = btn.getBounds().getCenter();
        hud.handleMouseMove(c);
        hud.handleLeftPress(c);
        return hud.handleLeftRelease(c);
    };

    CHECK(clickHudBtn(hud.getClaimDrawButton()) == chess::gui::HudAction::ClaimDraw);
    CHECK(game.claimThreefoldRepetition());
    hud.syncWithGame(game);
    CHECK(chess::gui::GameplayHud::statusLabel(game) == "Draw - 3-Fold Repetition");
    CHECK(!hud.isClaimDrawVisible()); // Hidden once game is over

    CHECK(clickHudBtn(hud.getRestartButton()) == chess::gui::HudAction::RestartGame);
    CHECK(clickHudBtn(hud.getMainMenuButton()) == chess::gui::HudAction::MainMenu);
}

bool sendClick(chess::gui::AppSession& session, sf::Vector2f viewPos)
{
    const sf::Vector2i pt{static_cast<int>(viewPos.x), static_cast<int>(viewPos.y)};
    if (session.handleInputEvent({chess::input::InputEventType::MouseMoved, pt}, viewPos))
    {
        return true;
    }
    if (session.handleInputEvent({chess::input::InputEventType::LeftPressed, pt}, viewPos))
    {
        return true;
    }
    return session.handleInputEvent({chess::input::InputEventType::LeftReleased, pt}, viewPos);
}

void enterMultiplayerNames(chess::gui::AppSession& session,
                           const std::string& p1Name,
                           const std::string& p2Name)
{
    CHECK(session.getState() == chess::gui::AppState::PlayerNameEntry);
    sendClick(session, session.getPlayerNameDialog().getPlayer1FieldBounds().getCenter());
    for (char ch : p1Name)
    {
        chess::input::InputEvent ev{chess::input::InputEventType::TextEntered, {0, 0}};
        ev.textChar = ch;
        session.handleInputEvent(ev, {0.f, 0.f});
    }
    session.handleInputEvent({chess::input::InputEventType::TabPressed, {0, 0}}, {0.f, 0.f});
    for (char ch : p2Name)
    {
        chess::input::InputEvent ev{chess::input::InputEventType::TextEntered, {0, 0}};
        ev.textChar = ch;
        session.handleInputEvent(ev, {0.f, 0.f});
    }
    CHECK(session.getPlayerNameDialog().areNamesValid());
    sendClick(session, session.getPlayerNameDialog().getStartButton().getBounds().getCenter());
}

void testPlayerNameDialogValidationAndEditing(const chess::resources::ResourceManager& resources)
{
    chess::gui::PlayerNameDialog dlg;
    dlg.updateLayout({1024u, 720u});

    // Initially empty -> disabled Start Game
    CHECK(!dlg.areNamesValid());
    CHECK(!dlg.getStartButton().isEnabled());
    CHECK(dlg.getFocusedFieldIndex() == 0);

    auto typeStr = [&](const std::string& text)
    {
        for (char c : text)
        {
            chess::input::InputEvent ev{chess::input::InputEventType::TextEntered, {0, 0}};
            ev.textChar = c;
            dlg.handleInputEvent(ev, {0.f, 0.f});
        }
    };

    // Whitespace-only is rejected; Start stays disabled
    typeStr("   ");
    CHECK(!dlg.areNamesValid());
    CHECK(!dlg.getStartButton().isEnabled());

    // Backspace clears buffer cleanly
    for (int i = 0; i < 3; ++i)
    {
        dlg.handleInputEvent({chess::input::InputEventType::BackspacePressed, {0, 0}}, {0.f, 0.f});
    }
    CHECK(dlg.getRawPlayer1Text().empty());

    // Typing + Left arrow + Delete + Home/End + internal spaces + trimming
    typeStr("  AlXice ");
    dlg.handleInputEvent({chess::input::InputEventType::HomePressed, {0, 0}}, {0.f, 0.f});
    dlg.handleInputEvent({chess::input::InputEventType::RightArrowPressed, {0, 0}}, {0.f, 0.f});
    dlg.handleInputEvent({chess::input::InputEventType::RightArrowPressed, {0, 0}}, {0.f, 0.f});
    dlg.handleInputEvent({chess::input::InputEventType::RightArrowPressed, {0, 0}}, {0.f, 0.f});
    dlg.handleInputEvent({chess::input::InputEventType::RightArrowPressed, {0, 0}}, {0.f, 0.f});
    dlg.handleInputEvent({chess::input::InputEventType::DeletePressed, {0, 0}}, {0.f, 0.f}); // deletes 'X' -> "  Alice "
    dlg.handleInputEvent({chess::input::InputEventType::EndPressed, {0, 0}}, {0.f, 0.f});
    CHECK(dlg.getPlayer1Name() == "Alice");

    // Identical name (ignoring case) in Player 2 is rejected
    dlg.handleInputEvent({chess::input::InputEventType::TabPressed, {0, 0}}, {0.f, 0.f});
    CHECK(dlg.getFocusedFieldIndex() == 1);
    typeStr("alice");
    CHECK(!dlg.areNamesValid());
    CHECK(!dlg.getStartButton().isEnabled());
    CHECK(!dlg.getValidationError().empty());

    // Switch back cleanly with click or replace with different valid name (with spaces, capped at 24)
    for (int i = 0; i < 5; ++i)
    {
        dlg.handleInputEvent({chess::input::InputEventType::BackspacePressed, {0, 0}}, {0.f, 0.f});
    }
    typeStr("Bob Van Der Berg");
    CHECK(dlg.areNamesValid());
    CHECK(dlg.getStartButton().isEnabled());
    CHECK(dlg.getPlayer2Name() == "Bob Van Der Berg");

    // Exceeding 24 chars is prevented
    typeStr("01234567890123456789");
    CHECK(dlg.getRawPlayer2Text().size() == chess::Player::MAX_NAME_LENGTH);

    // Offscreen render at multiple window sizes including min size 760x580
    const chess::resources::ResourceManager* resPtr = &resources;
    const sf::Font* font = resPtr->getFont("ui_bold");
    for (sf::Vector2u sz : {sf::Vector2u{760u, 580u}, sf::Vector2u{1024u, 720u}, sf::Vector2u{1280u, 860u}})
    {
        dlg.updateLayout(sz);
        sf::RenderTexture rt(sz);
        rt.clear(sf::Color(34, 34, 34));
        dlg.render(rt, font);
        rt.display();
    }

    // Escape cancels to Back
    CHECK(dlg.handleInputEvent({chess::input::InputEventType::EscapePressed, {0, 0}}, {0.f, 0.f}) ==
          chess::gui::PlayerNameAction::Back);
}

void testDialogsAndStateMachine(const chess::resources::ResourceManager& resources)
{
    ScopedGuiStorage tempStore("dialogs");
    chess::gui::AppSession session(chess::storage::FileStorage(tempStore.root));
    session.updateLayout({1024u, 720u});
    sf::RenderTexture rt({1024u, 720u});

    auto renderSession = [&]()
    {
        session.render(rt, resources);
        rt.display();
    };

    // 1. MainMenu -> Exit Confirmation (cancel via Escape, confirm exits)
    CHECK(session.getState() == chess::gui::AppState::MainMenu);
    CHECK(!session.requestRestartConfirmation()); // Invalid transition from MainMenu
    CHECK(!session.requestClaimDrawConfirmation());

    sendClick(session, session.getMainMenu().getExitButton().getBounds().getCenter());
    CHECK(session.getState() == chess::gui::AppState::Confirmation);
    CHECK(session.getDialog().getType() == chess::gui::DialogType::ExitConfirmation);
    CHECK(!session.requestExitConfirmation()); // Prevent duplicate dialog
    renderSession();

    session.handleInputEvent({chess::input::InputEventType::EscapePressed, {0, 0}}, {0.f, 0.f});
    CHECK(session.getState() == chess::gui::AppState::MainMenu);
    CHECK(!session.getDialog().isOpen());

    sendClick(session, session.getMainMenu().getExitButton().getBounds().getCenter());
    CHECK(sendClick(session, session.getDialog().getPrimaryButton().getBounds().getCenter())); // Confirm Exit

    // 2. MainMenu -> ModeSelection -> Multiplayer -> PlayerNameEntry (skips Difficulty) & Restart preserves names
    chess::gui::AppSession session2(chess::storage::FileStorage(tempStore.root));
    session2.updateLayout({1024u, 720u});
    sendClick(session2, session2.getMainMenu().getPlayButton().getBounds().getCenter());
    CHECK(session2.getState() == chess::gui::AppState::ModeSelection);
    sendClick(session2, session2.getMainMenu().getMultiplayerButton().getBounds().getCenter());
    CHECK(session2.getState() == chess::gui::AppState::PlayerNameEntry);
    enterMultiplayerNames(session2, "Alice", "Bob");
    CHECK(session2.getState() == chess::gui::AppState::Playing);
    CHECK(!session2.getGame().getDifficulty().has_value());
    CHECK(session2.getGame().isMoveHighlightingEnabled());
    CHECK(session2.getGame().getGameMode() == chess::GameMode::Multiplayer);
    CHECK(session2.getGame().getPlayer1().getName() == "Alice");
    CHECK(session2.getGame().getPlayer2().getName() == "Bob");

    // Play captures and king/rook moves, then arm a board selection
    auto playSquareClick = [&](const chess::Position& sq)
    {
        sendClick(session2, session2.getRenderer().boardToPixelCenter(sq));
    };
    playSquareClick({6, 4});
    playSquareClick({4, 4}); // e4
    playSquareClick({1, 3});
    playSquareClick({3, 3}); // d5
    playSquareClick({4, 4});
    playSquareClick({3, 3}); // exd5 (+1)
    playSquareClick({0, 4});
    playSquareClick({1, 3}); // Kd7 (revokes Black castling)
    playSquareClick({7, 4}); // Select White King e1

    // Click Restart Game -> Confirmation -> Cancel keeps match; Confirm resets everything
    sendClick(session2, session2.getHud().getRestartButton().getBounds().getCenter());
    CHECK(session2.getState() == chess::gui::AppState::Confirmation);
    CHECK(session2.getDialog().getType() == chess::gui::DialogType::RestartConfirmation);
    sendClick(session2, session2.getDialog().getSecondaryButton().getBounds().getCenter()); // Cancel
    CHECK(session2.getState() == chess::gui::AppState::Playing);
    CHECK(session2.getGame().getPlayer1().getScore() == 1);

    sendClick(session2, session2.getHud().getRestartButton().getBounds().getCenter());
    sendClick(session2, session2.getDialog().getPrimaryButton().getBounds().getCenter()); // Confirm Restart
    CHECK(session2.getState() == chess::gui::AppState::Playing);
    CHECK(session2.getGame().getGameMode() == chess::GameMode::Multiplayer);
    CHECK(!session2.getGame().getDifficulty().has_value());
    CHECK(session2.getGame().getPlayer1().getName() == "Alice");
    CHECK(session2.getGame().getPlayer2().getName() == "Bob");
    CHECK(session2.getGame().getCurrentTurn() == chess::PieceColor::White);
    CHECK(session2.getGame().getPlayer1().getScore() == 0);
    CHECK(session2.getGame().getPlayer2().getScore() == 0);
    CHECK(session2.getGame().getPlayer1().getCapturedPieces().empty());
    CHECK(session2.getGame().getBoard().getTotalPieceCount() == 32);
    CHECK(session2.getGame().getBoard().canCastle(chess::PieceColor::White, true));
    CHECK(session2.getGame().getBoard().canCastle(chess::PieceColor::Black, true));
    CHECK(session2.getGame().getHalfMoveClock() == 0);
    CHECK(session2.getGame().getCurrentPositionCount() == 1);
    CHECK(!session2.getBoardController().getVisualState().selectedSquare.has_value());

    // 3. Return to Main Menu Confirmation
    sendClick(session2, session2.getHud().getMainMenuButton().getBounds().getCenter());
    CHECK(session2.getState() == chess::gui::AppState::Confirmation);
    CHECK(session2.getDialog().getType() == chess::gui::DialogType::MainMenuConfirmation);
    sendClick(session2, session2.getDialog().getPrimaryButton().getBounds().getCenter());
    CHECK(session2.getState() == chess::gui::AppState::MainMenu);

    // 4. Eligible Draw Claim Dialog -> Game Over Dialog
    sendClick(session2, session2.getMainMenu().getPlayButton().getBounds().getCenter());
    sendClick(session2, session2.getMainMenu().getMultiplayerButton().getBounds().getCenter());
    enterMultiplayerNames(session2, "Cara", "Dan");
    CHECK(session2.getState() == chess::gui::AppState::Playing);
    for (int i = 0; i < 2; ++i)
    {
        playSquareClick({7, 6}); playSquareClick({5, 5});
        playSquareClick({0, 6}); playSquareClick({2, 5});
        playSquareClick({5, 5}); playSquareClick({7, 6});
        playSquareClick({2, 5}); playSquareClick({0, 6});
    }
    CHECK(session2.getHud().isClaimDrawVisible());
    sendClick(session2, session2.getHud().getClaimDrawButton().getBounds().getCenter());
    CHECK(session2.getState() == chess::gui::AppState::Confirmation);
    CHECK(session2.getDialog().getType() == chess::gui::DialogType::ClaimDrawConfirmation);
    sendClick(session2, session2.getDialog().getPrimaryButton().getBounds().getCenter());
    CHECK(session2.getState() == chess::gui::AppState::GameOver);
    CHECK(session2.getDialog().getType() == chess::gui::DialogType::GameOver);
    CHECK(session2.getGame().getDrawReason() == chess::DrawReason::ThreefoldRepetition);

    // Game Over Restart resets directly into Playing
    sendClick(session2, session2.getDialog().getPrimaryButton().getBounds().getCenter());
    CHECK(session2.getState() == chess::gui::AppState::Playing);
    CHECK(!session2.getGame().getDifficulty().has_value());

    // 5. Pawn Promotion Dialog (cannot dismiss via Escape, blocks board, promotes piece)
    const std::pair<chess::Position, chess::Position> promoMoves[] = {
        {{6, 1}, {4, 1}}, {{1, 0}, {3, 0}},
        {{4, 1}, {3, 0}}, {{0, 1}, {2, 2}},
        {{3, 0}, {2, 0}}, {{2, 2}, {4, 1}},
        {{2, 0}, {1, 1}}, {{4, 1}, {3, 3}},
        {{1, 1}, {0, 0}}
    };
    for (const auto& [from, to] : promoMoves)
    {
        playSquareClick(from);
        playSquareClick(to);
    }
    CHECK(session2.getState() == chess::gui::AppState::Promotion);
    CHECK(session2.getDialog().getType() == chess::gui::DialogType::Promotion);
    session2.handleInputEvent({chess::input::InputEventType::EscapePressed, {0, 0}}, {0.f, 0.f});
    CHECK(session2.getState() == chess::gui::AppState::Promotion); // Escape cannot cancel mandatory promotion
    session2.render(rt, resources);
    rt.display();

    sendClick(session2, session2.getDialog().getPromotionButton(0).getBounds().getCenter()); // Queen
    CHECK(session2.getState() == chess::gui::AppState::Playing);
    const auto* promoted = session2.getGame().getBoard().getPiece({0, 0});
    CHECK(promoted != nullptr && promoted->getType() == chess::PieceType::Queen);

    // 6. Checkmate -> Game Over Dialog -> Main Menu
    sendClick(session2, session2.getHud().getRestartButton().getBounds().getCenter());
    sendClick(session2, session2.getDialog().getPrimaryButton().getBounds().getCenter());
    playSquareClick({6, 5}); playSquareClick({5, 5});
    playSquareClick({1, 4}); playSquareClick({3, 4});
    playSquareClick({6, 6}); playSquareClick({4, 6});
    playSquareClick({0, 3}); playSquareClick({4, 7});
    CHECK(session2.getState() == chess::gui::AppState::GameOver);
    CHECK(session2.getDialog().getType() == chess::gui::DialogType::GameOver);
    session2.render(rt, resources);
    rt.display();

    sendClick(session2, session2.getDialog().getSecondaryButton().getBounds().getCenter()); // Main Menu
    CHECK(session2.getState() == chess::gui::AppState::MainMenu);
}

void testPolishAndMultiSizeResponsiveness(const chess::resources::ResourceManager& resources)
{
    const sf::Font* font = resources.getFont("ui_bold");
    CHECK(font != nullptr && font->isSmooth());

    ScopedGuiStorage tempStore("polish");
    chess::gui::AppSession session(chess::storage::FileStorage(tempStore.root));

    // 1. Zero-size / minimized updateLayout must safely preserve previous valid geometry
    session.updateLayout({1024u, 720u});
    const float prevSqSize = session.getRenderer().getSquareSize();
    session.updateLayout({0u, 0u});
    CHECK(session.getRenderer().getSquareSize() == prevSqSize);

    // 2. Test multiple window sizes (minimum, default, HD maximized, portrait)
    for (const sf::Vector2u size : {sf::Vector2u{760u, 580u},
                                    sf::Vector2u{1024u, 720u},
                                    sf::Vector2u{1920u, 1080u},
                                    sf::Vector2u{760u, 960u}})
    {
        session.updateLayout(size);
        const auto& renderer = session.getRenderer();
        const auto& hud = session.getHud();

        const sf::FloatRect board = renderer.getBoardArea();
        const sf::FloatRect sidebar = renderer.getSidebarArea();
        const sf::FloatRect grid = renderer.getGridBounds();

        CHECK(!board.findIntersection(sidebar).has_value());
        CHECK(std::abs(grid.size.x - grid.size.y) < 0.001f);
        CHECK(renderer.getSquareSize() > 0.f);
        CHECK(rectInside(sidebar, hud.getStatusCardBounds()));
        CHECK(rectInside(sidebar, hud.getPlayer1CardBounds()));
        CHECK(rectInside(sidebar, hud.getPlayer2CardBounds()));
        CHECK(rectInside(sidebar, hud.getSaveButton().getBounds()));
        CHECK(rectInside(sidebar, hud.getRestartButton().getBounds()));
        CHECK(rectInside(sidebar, hud.getMainMenuButton().getBounds()));

        // Verify mouse-to-board coordinate mapping accuracy at this window size
        for (int r : {0, 3, 7})
        {
            for (int c : {0, 4, 7})
            {
                const sf::Vector2f pt = renderer.boardToPixelCenter({r, c});
                const auto mapped = renderer.pixelToBoard(pt);
                CHECK(mapped.has_value() && *mapped == (chess::Position{r, c}));
            }
        }

        sf::RenderTexture rt(size);
        session.render(rt, resources);
        rt.display();
    }

    // 3. King-in-check visual indicator + subtle transition updates
    session.updateLayout({1024u, 720u});
    sendClick(session, session.getMainMenu().getPlayButton().getBounds().getCenter());
    session.update(0.05f);
    sendClick(session, session.getMainMenu().getMultiplayerButton().getBounds().getCenter());
    session.update(0.05f);
    enterMultiplayerNames(session, "Eve", "Frank");
    session.update(0.30f);

    auto playSq = [&](const chess::Position& sq)
    {
        sendClick(session, session.getRenderer().boardToPixelCenter(sq));
    };
    playSq({6, 4}); playSq({4, 4}); // 1. e4
    playSq({1, 4}); playSq({3, 4}); // 1... e5
    playSq({7, 3}); playSq({3, 7}); // 2. Qh5
    playSq({1, 6}); playSq({2, 6}); // 2... g6
    playSq({3, 7}); playSq({3, 4}); // 3. Qxe5+ (Frank at e8={0,4} is in Check)

    CHECK(session.getGame().getStatus() == chess::GameStatus::Check);
    CHECK(chess::gui::GameplayHud::statusLabel(session.getGame()) == "Check - Frank!");
    CHECK(session.getBoardController().getVisualState().checkedKingSquare == (chess::Position{0, 4}));

    sf::RenderTexture checkRt({1024u, 720u});
    session.render(checkRt, resources);
    checkRt.display();
    const sf::Image checkImg = checkRt.getTexture().copyToImage();
    const sf::FloatRect e8Rect = session.getRenderer().getSquareRect(0, 4);
    const sf::Color innerCheckPixel = checkImg.getPixel({
        static_cast<unsigned int>(e8Rect.position.x + e8Rect.size.x * 0.5f),
        static_cast<unsigned int>(e8Rect.position.y + 4.f)
    });
    CHECK(innerCheckPixel == sf::Color(242, 242, 242));

    // Resolve check (3... Qe7) -> check indicator clears
    playSq({0, 3}); playSq({1, 4});
    CHECK(session.getGame().getStatus() == chess::GameStatus::InProgress);
    CHECK(!session.getBoardController().getVisualState().checkedKingSquare.has_value());

    // 4. Missing-font & empty ResourceManager safety (renders without crashing)
    {
        chess::resources::ResourceManager emptyRes;
        CHECK(!emptyRes.loadFont("missing_font", "nonexistent/font.ttf"));
        CHECK(!emptyRes.getLastError().empty());
        sf::RenderTexture fallbackRt({1024u, 720u});
        session.render(fallbackRt, emptyRes);
        fallbackRt.display();
    }

    // 5. ResourceManager clear/reload + repeated GUI restarts (10x)
    {
        chess::resources::ResourceManager reloadRes;
        const auto assetsDir = chess::gui::Application::resolveAssetsDirectory({});
        for (int cycle = 0; cycle < 3; ++cycle)
        {
            CHECK(chess::gui::Application::loadChessAssets(reloadRes, assetsDir));
            CHECK(reloadRes.hasTexture("w_king") && reloadRes.hasFont("ui_bold"));
            reloadRes.clear();
            CHECK(!reloadRes.hasTexture("w_king") && !reloadRes.hasFont("ui_bold"));
        }

        for (int i = 0; i < 10; ++i)
        {
            playSq({6, 4});
            playSq({4, 4});
            sendClick(session, session.getHud().getRestartButton().getBounds().getCenter());
            sendClick(session, session.getDialog().getPrimaryButton().getBounds().getCenter());
            CHECK(session.getState() == chess::gui::AppState::Playing);
            CHECK(session.getGame().getCurrentTurn() == chess::PieceColor::White);
            CHECK(session.getGame().getBoard().isEmpty({4, 4}));
        }
    }
}

} // namespace

void testSaveLoadAndHistoryGuiFlows(const chess::resources::ResourceManager& resources)
{
    ScopedGuiStorage tempStore("save_load_history_gui");
    sf::RenderTexture rt({1024u, 720u});

    std::string savedMatchId;
    // 1. Start match, play moves with capture, save via Save Game button, then leave via Save and Exit
    {
        chess::gui::AppSession session(chess::storage::FileStorage(tempStore.root));
        session.updateLayout({1024u, 720u});

        sendClick(session, session.getMainMenu().getPlayButton().getBounds().getCenter());
        sendClick(session, session.getMainMenu().getMultiplayerButton().getBounds().getCenter());
        enterMultiplayerNames(session, "Alice Smith", "Bob Jones");
        CHECK(session.getState() == chess::gui::AppState::Playing);
        savedMatchId = session.getGame().getGameId();

        auto playSq = [&](const chess::Position& sq)
        {
            sendClick(session, session.getRenderer().boardToPixelCenter(sq));
        };
        playSq({6, 4}); playSq({4, 4}); // 1. e4
        playSq({1, 5}); playSq({3, 5}); // 1... f5
        playSq({4, 4}); playSq({3, 5}); // 2. exf5 (P1 score = 1)
        CHECK(session.hasUnsavedProgress());

        // Click Save Game -> Notification -> OK
        sendClick(session, session.getHud().getSaveButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::Confirmation);
        CHECK(session.getDialog().getType() == chess::gui::DialogType::Notification);
        session.render(rt, resources);
        rt.display();
        sendClick(session, session.getDialog().getPrimaryButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::Playing);
        CHECK(!session.hasUnsavedProgress());

        // Make another move (2... g5) -> Main Menu prompts Save and Exit / Exit Without Saving / Cancel
        playSq({1, 6}); playSq({3, 6}); // 2... g5
        CHECK(session.hasUnsavedProgress());
        sendClick(session, session.getHud().getMainMenuButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::Confirmation);
        CHECK(session.getDialog().getType() == chess::gui::DialogType::UnfinishedMainMenuConfirmation);

        // Cancel keeps playing
        sendClick(session, session.getDialog().getTertiaryButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::Playing);

        // Window close X also triggers 3-option dialog on unfinished game
        CHECK(!session.requestWindowClose());
        CHECK(session.getDialog().getType() == chess::gui::DialogType::UnfinishedExitConfirmation);
        // Save and Exit saves and closes cleanly
        CHECK(sendClick(session, session.getDialog().getPrimaryButton().getBounds().getCenter()));
    }

    // 2. New AppSession (app restart) -> Load Game screen -> Resume -> Finish Checkmate -> Game History
    {
        chess::gui::AppSession session(chess::storage::FileStorage(tempStore.root));
        session.updateLayout({1024u, 720u});

        sendClick(session, session.getMainMenu().getLoadGameButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::SavedGames);
        CHECK(session.getSavedGamesScreen().getSavedGames().size() == 1);
        CHECK(session.getSavedGamesScreen().getSavedGames()[0].gameId == savedMatchId);
        CHECK(session.getSavedGamesScreen().getSavedGames()[0].completedMoves == 4);
        session.render(rt, resources);
        rt.display();

        // Continue saved match
        sendClick(session, session.getSavedGamesScreen().getContinueButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::Playing);
        CHECK(session.getGame().getGameId() == savedMatchId);
        CHECK(session.getGame().getPlayer1().getScore() == 1);
        CHECK(session.getGame().getPlayer1().getName() == "Alice Smith");
        CHECK(session.getGame().getPlayer2().getName() == "Bob Jones");
        CHECK(session.getGame().getCurrentTurn() == chess::PieceColor::White);
        CHECK(!session.getGame().getDifficulty().has_value());

        // Finish match from resumed board (3. Qh5#)
        auto playSq = [&](const chess::Position& sq)
        {
            sendClick(session, session.getRenderer().boardToPixelCenter(sq));
        };
        playSq({7, 3}); playSq({3, 7}); // 3. d1 -> h5#
        CHECK(session.getState() == chess::gui::AppState::GameOver);

        // Completed game was automatically recorded and removed from unfinished saves
        CHECK(!session.getSaveManager().hasSavedGame(savedMatchId));
        CHECK(session.getHistoryManager().hasRecord(savedMatchId));

        sendClick(session, session.getDialog().getSecondaryButton().getBounds().getCenter()); // Main Menu
        CHECK(session.getState() == chess::gui::AppState::MainMenu);

        // Open Game History -> View Details -> Delete Record
        sendClick(session, session.getMainMenu().getHistoryButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::GameHistory);
        CHECK(session.getHistoryScreen().getRecords().size() == 1);
        session.render(rt, resources);
        rt.display();

        sendClick(session, session.getHistoryScreen().getDetailsButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::GameHistoryDetails);
        CHECK(session.getHistoryDetailsScreen().getRecord().gameId == savedMatchId);
        CHECK(session.getHistoryDetailsScreen().getRecord().player1Name == "Alice Smith");
        CHECK(session.getHistoryDetailsScreen().getRecord().player2Name == "Bob Jones");
        CHECK(session.getHistoryDetailsScreen().getRecord().totalMoves == 5);
        session.render(rt, resources);
        rt.display();

        // Delete from details screen -> confirmation -> back to empty Game History
        sendClick(session, session.getHistoryDetailsScreen().getDeleteButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::Confirmation);
        sendClick(session, session.getDialog().getPrimaryButton().getBounds().getCenter());
        CHECK(session.getState() == chess::gui::AppState::GameHistory);
        CHECK(session.getHistoryScreen().getRecords().empty());
    }

    // 3. Single Player GUI workflow: Play -> AI async turn -> Expert hides hints -> HUD status
    {
        chess::ai::AISearchConfig fastAi;
        fastAi.mediumDepth = 2;
        fastAi.expertDepth = 4;
        fastAi.randomSeed = 19u;

        chess::gui::AppSession spSession(chess::storage::FileStorage(tempStore.root), fastAi);
        spSession.updateLayout({1024u, 720u});

        sendClick(spSession, spSession.getMainMenu().getPlayButton().getBounds().getCenter());
        CHECK(spSession.getState() == chess::gui::AppState::ModeSelection);
        sendClick(spSession, spSession.getMainMenu().getSinglePlayerButton().getBounds().getCenter());
        CHECK(spSession.getState() == chess::gui::AppState::DifficultySelection);
        sendClick(spSession, spSession.getMainMenu().getExpertButton().getBounds().getCenter());
        CHECK(spSession.getState() == chess::gui::AppState::Playing);
        CHECK(spSession.getGame().isSinglePlayer());

        // Expert Single Player hides legal destination highlights on human selection
        sendClick(spSession, spSession.getRenderer().boardToPixelCenter({6, 4}));
        CHECK(spSession.getBoardController().getVisualState().selectedSquare == (chess::Position{6, 4}));
        CHECK(spSession.getBoardController().getVisualState().legalMoveHighlights.empty());
        CHECK(spSession.getBoardController().getVisualState().legalCaptureHighlights.empty());

        // Play e2 -> e4: computer turn starts asynchronously and blocks human clicks on e7
        sendClick(spSession, spSession.getRenderer().boardToPixelCenter({4, 4}));
        CHECK(spSession.getGame().isComputerTurn());
        CHECK(spSession.isComputerThinking());
        CHECK(chess::gui::GameplayHud::statusLabel(spSession.getGame(), true) ==
              "Computer is thinking...");

        sendClick(spSession, spSession.getRenderer().boardToPixelCenter({1, 4}));
        CHECK(!spSession.getBoardController().getVisualState().selectedSquare.has_value());

        const auto t0 = std::chrono::steady_clock::now();
        while (spSession.getGame().getCurrentTurn() == chess::PieceColor::Black &&
               std::chrono::steady_clock::now() - t0 < std::chrono::seconds(5))
        {
            spSession.update(0.016f);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        CHECK(spSession.getGame().getCurrentTurn() == chess::PieceColor::White);
        CHECK(spSession.getGame().getMoveHistory().size() == 2);
        spSession.render(rt, resources);
        rt.display();

        // Confirm Restart preserves Single Player Expert difficulty
        sendClick(spSession, spSession.getHud().getRestartButton().getBounds().getCenter());
        CHECK(spSession.getState() == chess::gui::AppState::Confirmation);
        sendClick(spSession, spSession.getDialog().getPrimaryButton().getBounds().getCenter());
        CHECK(spSession.getState() == chess::gui::AppState::Playing);
        CHECK(spSession.getGame().isSinglePlayer());
        CHECK(spSession.getGame().getDifficulty() == chess::Difficulty::Expert);
    }
}

int main(int /*argc*/, char* argv[])
{
    const std::filesystem::path exePath =
        (argv != nullptr && argv[0] != nullptr) ? std::filesystem::path(argv[0])
                                                : std::filesystem::path{};

    chess::resources::ResourceManager resources;
    const auto assetsDir = chess::gui::Application::resolveAssetsDirectory(exePath);

    CHECK(!resources.loadTexture("missing", assetsDir / "pieces" / "does_not_exist.png"));
    CHECK(!resources.getLastError().empty());

    CHECK(chess::gui::Application::loadChessAssets(resources, assetsDir));
    const sf::Texture* firstQueenTex = resources.getTexture("w_queen");
    CHECK(firstQueenTex != nullptr);
    CHECK(chess::gui::Application::loadChessAssets(resources, assetsDir));
    CHECK(resources.getTexture("w_queen") == firstQueenTex);

    chess::gui::Renderer renderer;
    testCoordinateMappingAndResizing(renderer);
    testInputHandlerEvents();

    // Offscreen board render verification
    renderer.updateLayout({1024u, 720u});
    sf::RenderTexture renderTarget({1024u, 720u});
    chess::Game game(chess::GameMode::Multiplayer);

    renderer.clear(renderTarget);
    renderer.render(renderTarget, resources, game);
    renderTarget.display();

    const sf::Color lightSq(216, 216, 216);
    const sf::Color darkSq(112, 112, 112);

    const sf::Image initialImage = renderTarget.getTexture().copyToImage();
    CHECK(squareCenterMatchesColor(initialImage, renderer, 2, 2, lightSq));
    CHECK(squareCenterMatchesColor(initialImage, renderer, 2, 3, darkSq));
    CHECK(squareHasRenderedPiece(initialImage, renderer, 0, 3, darkSq));
    CHECK(squareHasRenderedPiece(initialImage, renderer, 7, 3, lightSq));
    CHECK(squareHasRenderedPiece(initialImage, renderer, 6, 4, lightSq));
    CHECK(squareCenterMatchesColor(initialImage, renderer, 4, 4, lightSq));

    CHECK(game.makeMove({6, 4}, {4, 4}));
    renderer.clear(renderTarget);
    renderer.render(renderTarget, resources, game);
    renderTarget.display();

    const sf::Image afterMoveImage = renderTarget.getTexture().copyToImage();
    CHECK(squareCenterMatchesColor(afterMoveImage, renderer, 6, 4, lightSq));
    CHECK(squareHasRenderedPiece(afterMoveImage, renderer, 4, 4, lightSq));

    testMouseAndKeyboardInteractions(resources);
    testButtonAndMainMenu(resources);
    testPlayerNameDialogValidationAndEditing(resources);
    testDifficultyHighlightModes(resources);
    testGameplayHudAndLayout(resources);
    testDialogsAndStateMachine(resources);
    testPolishAndMultiSizeResponsiveness(resources);
    testSaveLoadAndHistoryGuiFlows(resources);

    if (g_failures > 0)
    {
        return 1;
    }

    std::cout << "All graphical chessboard and input interaction tests passed.\n";
    return 0;
}
