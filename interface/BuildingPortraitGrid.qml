import QtQuick
import QtQuick.Controls
import "./dialogs"

Flickable {
	id: portrait_grid_flickable
	height: ((64 + 2) * visible_rows * scale_factor) + portrait_grid.spacing * (visible_rows - 1)
	contentHeight: contentItem.childrenRect.height
	boundsBehavior: Flickable.StopAtBounds
	clip: true
	
	property int visible_rows: 3
	property var building_slots: []
	
	Grid {
		id: portrait_grid
		anchors.horizontalCenter: parent.horizontalCenter
		columns: 3
		spacing: 8 * scale_factor
		
		Repeater {
			model: building_slots
			
			PortraitGridItem {
				portrait_identifier: wonder ? wonder.portrait.identifier : (building ? building.portrait.identifier : "building_slot")
				
				readonly property var building_slot: model.modelData
				readonly property var building: building_slot.building
				readonly property var wonder: building_slot.wonder
				
				Image {
					id: under_construction_icon
					anchors.horizontalCenter: parent.horizontalCenter
					anchors.verticalCenter: parent.verticalCenter
					source: "image://icon/cog"
					visible: building_slot.under_construction_building !== null
				}
				
				onClicked: {
					if (building !== null) {
						building_dialog.building_slot = building_slot
						building_dialog.open()
					} else if (building_slot.domain === metternich.game.player_domain) { //FIXME: also allow building in vassal holdings, or in friendly/neutral holdings in owned provinces
						if (building_slot.under_construction_building !== null) {
							cancel_construction_dialog.building_slot = building_slot
							cancel_construction_dialog.open()
						} else {
							var buildable_building = building_slot.get_buildable_building(false, false)
							var unbuildable_reason = (buildable_building !== null ? building_slot.can_build_building_qstring(buildable_building, true, true) : "")
							if (buildable_building !== null && unbuildable_reason.length === 0) {
								build_building_dialog.building_slot = building_slot
								build_building_dialog.building = buildable_building
								build_building_dialog.open()
							} else {
								metternich.defines.error_sound.play()
							}
						}
					} else {
						metternich.defines.error_sound.play()
					}
				}
				
				onEntered: {
					if (wonder !== null) {
						status_text = wonder.name
					} else if (building !== null) {
						status_text = building.name
					} else {
						status_text = building_slot.type.name + " Slot"
					}
					
					if (building_slot.under_construction_building !== null) {
						middle_status_text = "Constructing " + building_slot.under_construction_building.name + " (" + building_slot.get_construction_progress_qstring() + "% Complete)"
					} else if (building === null && building_slot.domain === metternich.game.player_domain) { //FIXME: also allow building in vassal holdings, or in friendly/neutral holdings in owned provinces
						var buildable_building = building_slot.get_buildable_building(false, false)
						if (buildable_building !== null) {
							var unbuildable_reason = building_slot.can_build_building_qstring(buildable_building, true, true)
							if (unbuildable_reason.length > 0) {
								middle_status_text = unbuildable_reason
							} else {
								middle_status_text = "Click to build " + metternich.get_indefinite_article(buildable_building.name) + " " + buildable_building.name
							}
						} else {
							middle_status_text = ""
						}
					} else {
						middle_status_text = ""
					}
				}
				
				onExited: {
					status_text = ""
					middle_status_text = ""
				}
			}
		}
	}
}
