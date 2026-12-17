#include "MovementController.h"

MovementController::MovementController(World& world)
    : world_(world) {}

ActionResult MovementController::TryStep(
    Robot& robot, const Position& destination) {

    GameField& field = world_.GetField();
    if (!robot.IsAlive() || !field.ContainsRobot(robot) || !field.IsInside(destination)) {
        return ActionResult::Blocked;
    }
    Position origin = field.GetRobotPosition(robot);

    bool isNeighbor =
        origin.ManhattanDistanceTo(destination) == 1;

    if (!isNeighbor || !field.IsInside(destination)) {
        return ActionResult::Blocked;
    }

    const Cell& destinationCell = field.GetCell(destination);

    if (!destinationCell.IsPassable()) {
        return ActionResult::Blocked;
    }

    if (Robot* occupant = destinationCell.GetOccupant()) {
        return Interact(robot, *occupant);
    }

    if (!robot.TrySpendMovement(destinationCell.GetMovementCost())) {
        return ActionResult::NotEnoughMovement;
    }

    field.TryMoveRobot(robot, destination);
    return ActionResult::Moved;
}

ActionResult MovementController::Interact(
    Robot& actor, Robot& target) {

    ActionResult result = actor.InteractWith(target);

    if (!target.IsAlive()) {
        world_.GetField().RemoveRobot(target);
    }

    return result;
}
