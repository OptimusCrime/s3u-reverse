#pragma once

namespace s3re::game {
struct CLogicThread;
}

namespace s3re::tooling {

// --trade-test <tick> (S3RE_TRADE_TEST): at that game tick every player with
// a home places a marketplace (PlaceBuilding); once it is built, the player
// sets its trade route and orders with SetTradeRoute commands, so the trade
// code runs (trade_test.cpp). Called by the logic step hook after each
// step, in original mode too.
void TradeTestIfDue(game::CLogicThread* self);

}  // namespace s3re::tooling
