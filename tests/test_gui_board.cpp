#include "game/Game.hpp"
#include "gui/Application.hpp"
#include "gui/Button.hpp"
#include "gui/GameplayHud.hpp"
#include "gui/MainMenu.hpp"
#include "gui/Renderer.hpp"
#include "input/BoardController.hpp"
#include "input/InputHandler.hpp"
#include "resources/ResourceManager.hpp"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/RenderTexture.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <cmath>
#include <iostream>

namespace
{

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

    chess::Game game(chess::Difficulty::Medium);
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

    // Click Play Game -> shows Easy, Medium, Expert immediately
    CHECK(clickBtn(menu, menu.getPlayButton()) == chess::gui::MenuAction::None);
    CHECK(menu.getCurrentView() == chess::gui::MenuView::DifficultySelect);

    // Escape returns to Root; clicking Exit returns MenuAction::Exit
    menu.handleEscape();
    CHECK(menu.getCurrentView() == chess::gui::MenuView::Root);
    CHECK(clickBtn(menu, menu.getExitButton()) == chess::gui::MenuAction::Exit);

    // Enter DifficultySelect and test Easy, Medium, Expert actions
    CHECK(clickBtn(menu, menu.getPlayButton()) == chess::gui::MenuAction::None);
    CHECK(clickBtn(menu, menu.getEasyButton()) == chess::gui::MenuAction::StartEasy);
    CHECK(clickBtn(menu, menu.getMediumButton()) == chess::gui::MenuAction::StartMedium);
    CHECK(clickBtn(menu, menu.getExpertButton()) == chess::gui::MenuAction::StartExpert);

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

    auto setupCaptureScenario = [](chess::Difficulty diff)
    {
        chess::Game g(diff);
        CHECK(g.makeMove({6, 4}, {4, 4})); // 1. e4
        CHECK(g.makeMove({1, 3}, {3, 3})); // 1... d5
        return g; // White e4 pawn can move to e5 (4->3) OR capture d5 (3,3)
    };

    // EASY & MEDIUM: selected piece + legal destinations + legal captures highlighted
    for (const auto diff : {chess::Difficulty::Easy, chess::Difficulty::Medium})
    {
        chess::Game game = setupCaptureScenario(diff);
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

    // EXPERT: selected piece highlighted, NO legal move dots or capture rings, same rules enforced
    {
        chess::Game game = setupCaptureScenario(chess::Difficulty::Expert);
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
        CHECK(rectInside(sidebar, hud.getRestartButton().getBounds()));
        CHECK(rectInside(sidebar, hud.getMainMenuButton().getBounds()));

        CHECK(!hud.getPlayer1CardBounds().findIntersection(hud.getPlayer2CardBounds()).has_value());
        CHECK(!hud.getRestartButton().getBounds().findIntersection(hud.getMainMenuButton().getBounds()).has_value());
    }

    // 2. Verify active-turn highlight border swaps, captured-piece rendering, and buttons
    renderer.updateLayout({1024u, 720u});
    hud.updateLayout(renderer.getSidebarArea());

    chess::Game game(chess::Difficulty::Easy);
    hud.syncWithGame(game);
    CHECK(!hud.isClaimDrawVisible());
    CHECK(chess::gui::GameplayHud::difficultyLabel(game.getDifficulty()) == "Easy");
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

} // namespace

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
    chess::Game game(chess::Difficulty::Medium);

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
    testDifficultyHighlightModes(resources);
    testGameplayHudAndLayout(resources);

    if (g_failures > 0)
    {
        return 1;
    }

    std::cout << "All graphical chessboard and input interaction tests passed.\n";
    return 0;
}
