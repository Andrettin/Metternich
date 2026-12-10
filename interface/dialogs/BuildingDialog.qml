import QtQuick
import QtQuick.Controls
import ".."

DialogBase {
	id: building_dialog
	title: wonder ? wonder.name : (building ? building.name : "")
	width: Math.max(content_column.width + 8 * scale_factor * 2, 256 * scale_factor)
	height: content_column.y + content_column.height + 8 * scale_factor
	
	property var building_slot: null
	readonly property var building: building_slot ? building_slot.building : null
	readonly property var wonder: building_slot ? building_slot.wonder : null
	readonly property string modifier_string: building_slot ? building_slot.modifier_string : 0
	
	UpgradeBuildingButton {
		id: upgrade_building_button
		anchors.top: parent.top
		anchors.topMargin: 8 * scale_factor
		anchors.right: parent.right
		anchors.rightMargin: 8 * scale_factor
	}
	
	Column {
		id: content_column
		anchors.top: title_item.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		spacing: 16 * scale_factor
		
		SmallText {
			id: modifier_label
			anchors.horizontalCenter: parent.horizontalCenter
			text: format_text(modifier_string)
			visible: building && modifier_string.length > 0
		}
		
		ItemShopGrid {
			id: item_shop_grid
			item_slots: building_slot ? building_slot.item_slots : []
			visible: building_slot && building_slot.item_slots.length > 0
		}
		
		TextButton {
			id: ok_button
			anchors.horizontalCenter: parent.horizontalCenter
			text: "OK"
			onClicked: {
				building_dialog.building_slot = null
				building_dialog.close()
			}
		}
	}
}
