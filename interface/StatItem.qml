import QtQuick
import QtQuick.Controls

Item {
	id: stat_item
	width: stat_icon.width + (4 * scale_factor) + stat_label.width
	height: Math.max(stat_icon.height, stat_label.height)
	
	property string name: ""
	property string icon_identifier: ""
	property string text: ""

	Image {
		id: stat_icon
		source: icon_identifier.length > 0 ? ("image://icon/" + icon_identifier) : "image://empty/"
		anchors.verticalCenter: parent.verticalCenter
		anchors.left: parent.left
	}

	SmallText {
		id: stat_label
		text: stat_item.text
		anchors.verticalCenter: parent.verticalCenter
		anchors.left: stat_icon.right
		anchors.leftMargin: 4 * scale_factor
	}

	MouseArea {
		anchors.top: stat_icon.top
		anchors.bottom: stat_icon.bottom
		anchors.left: stat_icon.left
		anchors.right: stat_label.right
		hoverEnabled: true
		
		onEntered: {
			status_text = stat_item.name
		}
		onExited: {
			status_text = ""
		}
	}
}
