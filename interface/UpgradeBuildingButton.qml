import QtQuick
import QtQuick.Controls

IconButton {
	id: upgrade_building_button
	icon_identifier: (building_slot && building_slot.under_construction_building) ? "skull" : "cog"
	visible: building_slot && (building_slot.under_construction_building || buildable_building !== null) && building_slot.domain === metternich.game.player_domain
	enabled: building_slot && (building_slot.under_construction_building || can_build_building)
	tooltip: enabled ? "" : small_text(unbuildable_reason)
	
	readonly property var buildable_building: building_slot && building_slot.under_construction_building === null ? building_slot.get_buildable_building(false, false) : null
	readonly property string unbuildable_reason: building_slot && buildable_building && building_slot.under_construction_building === null ? building_slot.can_build_building_qstring(buildable_building, true, true) : ""
	readonly property bool can_build_building: unbuildable_reason.length === 0
	
	onReleased: {
		if (building_slot.under_construction_building !== null) {
			cancel_construction_dialog.building_slot = building_slot
			cancel_construction_dialog.open()
			cancel_construction_dialog.receive_focus()
		} else {
			build_building_dialog.building_slot = building_slot
			build_building_dialog.building = buildable_building
			build_building_dialog.open()
			build_building_dialog.receive_focus()
		}
		
		update_status_text()
	}
	
	onHoveredChanged: {
		if (hovered) {
			update_status_text()
		} else {
			status_text = ""
		}
	}
	
	function update_status_text() {
		if (building_slot.under_construction_building) {
			status_text = "Cancel " + building_slot.under_construction_building.name + " construction"
		} else {
			status_text = "Upgrade to " + buildable_building.name
		}
	}
}
