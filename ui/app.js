const folderPicker = document.getElementById("folderPicker");
const filePicker = document.getElementById("filePicker");
const fileStatus = document.getElementById("fileStatus");
const astMeta = document.getElementById("astMeta");
const astCanvas = document.getElementById("astCanvas");

// D3 全局变量
let svgGroup, zoomBehavior, rootNodeData, d3Svg;
let nodeIdCounter = 0;

// 节点尺寸与间距配置 (略微加高以容纳代码块样式的文本)
const nodeWidth = 180;
const nodeHeight = 64;
const siblingSpacing = 24;
const levelSpacing = 90;

folderPicker.addEventListener("change", (e) => handleFiles(e.target.files));
filePicker.addEventListener("change", (e) => handleFiles(e.target.files));

async function handleFiles(filesArray) {
  const files = Array.from(filesArray || []);
  if (!files.length) return;

  const astFiles = files.filter((file) => file.name.endsWith(".ast.json"));
  if (!astFiles.length) {
    fileStatus.textContent = "未找到 .ast.json 文件";
    return;
  }

  fileStatus.textContent = `已加载: ${astFiles[0].name}`;
  try {
    const json = JSON.parse(await astFiles[0].text());
    renderD3Tree(json);
  } catch (err) {
    fileStatus.textContent = "无效的 AST JSON 文件";
  }
}

// 递归展开所有节点
function expandAll(d) {
  if (d._children) {
    d.children = d._children;
    d._children = null;
  }
  if (d.children) {
    d.children.forEach(expandAll);
  }
}

// 递归折叠根节点下的所有节点
function collapseAll(d) {
  if (d.children) {
    d._children = d.children;
    d._children.forEach(collapseAll);
    d.children = null;
  }
}

function renderD3Tree(data) {
  astCanvas.innerHTML = "";
  
  d3Svg = d3.select("#astCanvas").append("svg")
    .attr("width", "100%")
    .attr("height", "100%")
    .style("cursor", "grab");

  // 增加一个额外的 g 作为 padding 层，防止边界裁剪
  const paddingGroup = d3Svg.append("g").attr("transform", "translate(0, 20)");
  svgGroup = paddingGroup.append("g");

  zoomBehavior = d3.zoom()
    .scaleExtent([0.1, 3])
    .on("start", () => d3Svg.style("cursor", "grabbing"))
    .on("end", () => d3Svg.style("cursor", "grab"))
    .on("zoom", (event) => {
      svgGroup.attr("transform", event.transform);
    });

  d3Svg.call(zoomBehavior);

  const containerWidth = document.getElementById('astCanvas').clientWidth;
  d3Svg.call(zoomBehavior.transform, d3.zoomIdentity.translate(containerWidth / 2, 40).scale(1));

  rootNodeData = d3.hierarchy(data);
  rootNodeData.x0 = 0;
  rootNodeData.y0 = 0;
  
  // 更新右上角 Meta 信息（加入总节点数统计功能）
  const totalNodes = rootNodeData.descendants().length;
  astMeta.innerHTML = `
    <span>根节点: <strong>${data.name}</strong></span>
    <span class="meta-badge">节点总数: ${totalNodes}</span>
  `;

  // 默认完全展开
  updateTree(rootNodeData);
}

function updateTree(source) {
  const treeMap = d3.tree().nodeSize([nodeWidth + siblingSpacing, nodeHeight + levelSpacing]);
  const treeData = treeMap(rootNodeData);
  const nodes = treeData.descendants();
  const links = treeData.links();

  // ----- 渲染节点 -----
  const node = svgGroup.selectAll("g.node")
    .data(nodes, d => d.id || (d.id = ++nodeIdCounter));

  const nodeEnter = node.enter().append("g")
    .attr("class", "node")
    .attr("transform", d => `translate(${source.x0},${source.y0})`)
    .style("opacity", 0);

  // 宽度加缓冲量，让右侧悬浮徽章有空间渲染
  const foreignWidth = nodeWidth + 30; 
  
  nodeEnter.append("foreignObject")
    .attr("width", foreignWidth)
    .attr("height", nodeHeight + 20) // 增加高度缓冲
    .attr("x", -nodeWidth / 2) 
    .attr("y", -nodeHeight / 2)
    .style("overflow", "visible") 
    .append("xhtml:div")
    .attr("class", d => {
      let classes = "node-card ";
      if (d.depth === 0) classes += "node-root ";
      else if (d._children || d.children) classes += "node-parent ";
      else classes += "node-leaf ";
      return classes;
    })
    .style("width", `${nodeWidth}px`) 
    .style("min-height", `${nodeHeight}px`) // 改为 min-height 适应文本
    .html(d => `
      <div class="node-content" title="${d.data.name}${d.data.text ? ' | ' + d.data.text : ''}">
        <div class="node-name">${d.data.name}</div>
        ${d.data.text ? `<div class="node-text">${d.data.text}</div>` : ''}
      </div>
      ${(d._children || d.children) ? `<div class="node-badge">${d.children ? '-' : '+'}</div>` : ''}
    `)
    .on("click", (event, d) => {
      if (!d.children && !d._children) return; 
      if (d.children) {
        d._children = d.children; 
        d.children = null;
      } else {
        d.children = d._children; 
        d._children = null;
      }
      updateTree(d);
    });

  const nodeUpdate = nodeEnter.merge(node);
  
  nodeUpdate.transition().duration(400)
    .attr("transform", d => `translate(${d.x},${d.y})`)
    .style("opacity", 1);

  nodeUpdate.select(".node-card")
    .html(d => `
      <div class="node-content" title="${d.data.name}${d.data.text ? ' | ' + d.data.text : ''}">
        <div class="node-name">${d.data.name}</div>
        ${d.data.text ? `<div class="node-text">${d.data.text}</div>` : ''}
      </div>
      ${(d._children || d.children) ? `<div class="node-badge">${d.children ? '-' : '+'}</div>` : ''}
    `);

  const nodeExit = node.exit().transition().duration(400)
    .attr("transform", d => `translate(${source.x},${source.y})`)
    .style("opacity", 0)
    .remove();

  // ----- 渲染连线 -----
  const link = svgGroup.selectAll("path.link")
    .data(links, d => d.target.id);

  const linkEnter = link.enter().insert("path", "g")
    .attr("class", "link")
    .attr("d", d => {
      const o = { x: source.x0, y: source.y0 };
      return diagonal(o, o);
    });

  const linkUpdate = linkEnter.merge(link);
  linkUpdate.transition().duration(400)
    .attr("d", d => diagonal(d.source, d.target));

  link.exit().transition().duration(400)
    .attr("d", d => {
      const o = { x: source.x, y: source.y };
      return diagonal(o, o);
    })
    .remove();

  nodes.forEach(d => {
    d.x0 = d.x;
    d.y0 = d.y;
  });
}

function diagonal(s, t) {
  const sourceY = s.y + nodeHeight / 2;
  const targetY = t.y - nodeHeight / 2;
  return `M ${s.x} ${sourceY}
          C ${s.x} ${(sourceY + targetY) / 2},
            ${t.x} ${(sourceY + targetY) / 2},
            ${t.x} ${targetY}`;
}

document.getElementById("astZoomReset").addEventListener("click", () => {
  const containerWidth = document.getElementById('astCanvas').clientWidth;
  d3Svg.transition().duration(500).call(
    zoomBehavior.transform, 
    d3.zoomIdentity.translate(containerWidth / 2, 40).scale(1)
  );
});

document.getElementById("astExpandAll").addEventListener("click", () => {
  if(!rootNodeData) return;
  expandAll(rootNodeData);
  updateTree(rootNodeData);
});

document.getElementById("astCollapseAll").addEventListener("click", () => {
  if(!rootNodeData) return;
  if (rootNodeData.children) {
    rootNodeData.children.forEach(collapseAll);
  }
  updateTree(rootNodeData);
});